#include <stdint.h>
#include <stdbool.h>

#include "fsl_device_registers.h"
#include "fsl_clock.h"
#include "fsl_reset.h"
#include "fsl_gpio.h"
#include "fsl_ctimer.h"
#include "fsl_inputmux.h"

#include "app_config.h"
#include "app_time.h"
#include "sonar_app.h"

#define SONAR_TIMER          CTIMER1
#define SONAR_PERIOD_MS      60U      /* tiempo entre disparos */
#define SONAR_MAX_WAIT_MS    40U      /* espera maxima del eco desde el disparo */
#define SONAR_MIN_US         116U     /* ~2 cm */
#define SONAR_MAX_US         23200U   /* ~400 cm */
#define SONAR_TRIG_US        12U

typedef enum
{
    ST_IDLE = 0,
    ST_WAIT_RISE,
    ST_WAIT_FALL,
    ST_DONE
} sonar_state_t;

static volatile sonar_state_t s_state = ST_IDLE;
static volatile uint32_t s_t0 = 0U;
static volatile uint32_t s_t1 = 0U;
static volatile uint32_t s_edges = 0U;

static uint32_t s_lastTrigMs = 0U;
static uint32_t s_startMs = 0U;
static uint32_t s_mm = 0U;
static uint32_t s_pulseUs = 0U;
static uint32_t s_timeouts = 0U;
static uint32_t s_rangeErr = 0U;
static bool     s_new = false;
static bool     s_testHold = false;

/* t = valor del contador de 1 MHz en el flanco (captura o lectura de TC) */
static void Sonar_Edge(uint32_t t)
{
    s_edges++;
    if (s_state == ST_WAIT_RISE)
    {
        s_t0 = t;
        s_state = ST_WAIT_FALL;
    }
    else if (s_state == ST_WAIT_FALL)
    {
        s_t1 = t;
        s_state = ST_DONE;
    }
    else
    {
        /* flanco fuera de medicion: se ignora */
    }
}

#if (APP_ECHO_CAPTURE_HW == 0U)

void APP_ECHO_IRQHandler(void)
{
    uint32_t mask = (1UL << APP_ECHO_PIN);
    uint32_t flags = GPIO_GpioGetInterruptFlags(APP_ECHO_GPIO);

    if ((flags & mask) != 0U)
    {
        uint32_t t = SONAR_TIMER->TC;
        GPIO_GpioClearInterruptFlags(APP_ECHO_GPIO, mask);
        Sonar_Edge(t);
    }
    SDK_ISR_EXIT_BARRIER;
}

#else

/* El hardware guarda el contador en CR[0] en cada flanco de ECHO */
void CTIMER1_IRQHandler(void)
{
    uint32_t flags = CTIMER_GetStatusFlags(SONAR_TIMER);

    if ((flags & (uint32_t)kCTIMER_Capture0Flag) != 0U)
    {
        uint32_t t = SONAR_TIMER->CR[0];
        CTIMER_ClearStatusFlags(SONAR_TIMER, (uint32_t)kCTIMER_Capture0Flag);
        Sonar_Edge(t);
    }
    SDK_ISR_EXIT_BARRIER;
}

#endif

static void Trig_Pulse(void)
{
    uint32_t t0;

    GPIO_PinWrite(APP_TRIG_GPIO, APP_TRIG_PIN, 1U);
    t0 = SONAR_TIMER->TC;
    while ((uint32_t)(SONAR_TIMER->TC - t0) < SONAR_TRIG_US)
    {
    }
    GPIO_PinWrite(APP_TRIG_GPIO, APP_TRIG_PIN, 0U);
}

void Sonar_Init(void)
{
    ctimer_config_t cfg;
    gpio_pin_config_t outCfg;
    gpio_pin_config_t inCfg;

    /* ---- TRIG: salida en nivel bajo ---- */
    CLOCK_EnableClock(kCLOCK_GatePORT3);
    CLOCK_EnableClock(kCLOCK_GateGPIO3);
    RESET_ReleasePeripheralReset(kPORT3_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kGPIO3_RST_SHIFT_RSTn);

    APP_TRIG_PORT->PCR[APP_TRIG_PIN] = PORT_PCR_MUX(0U);
    outCfg.pinDirection = kGPIO_DigitalOutput;
    outCfg.outputLogic = 0U;
    GPIO_PinInit(APP_TRIG_GPIO, APP_TRIG_PIN, &outCfg);

    /* ---- CTIMER1: contador libre a 1 MHz ---- */
    CLOCK_SetClockDiv(kCLOCK_DivCTIMER1, 1U);
    CLOCK_AttachClk(kFRO_HF_to_CTIMER1);
    RESET_ReleasePeripheralReset(kCTIMER1_RST_SHIFT_RSTn);

    CTIMER_GetDefaultConfig(&cfg);
    cfg.prescale = (96000000U / 1000000U) - 1U;
    CTIMER_Init(SONAR_TIMER, &cfg);

    /* ---- ECHO ---- */
    CLOCK_EnableClock(APP_ECHO_PORT_CLK);
    CLOCK_EnableClock(APP_ECHO_GPIO_CLK);
    RESET_ReleasePeripheralReset(APP_ECHO_PORT_RST);
    RESET_ReleasePeripheralReset(APP_ECHO_GPIO_RST);

#if (APP_ECHO_CAPTURE_HW == 0U)
    APP_ECHO_PORT->PCR[APP_ECHO_PIN] = PORT_PCR_MUX(0U) | PORT_PCR_IBE(1U) | PORT_PCR_PE(1U) | PORT_PCR_PS(0U);
    inCfg.pinDirection = kGPIO_DigitalInput;
    inCfg.outputLogic = 0U;
    GPIO_PinInit(APP_ECHO_GPIO, APP_ECHO_PIN, &inCfg);

    GPIO_GpioClearInterruptFlags(APP_ECHO_GPIO, (1UL << APP_ECHO_PIN));
    GPIO_SetPinInterruptConfig(APP_ECHO_GPIO, APP_ECHO_PIN, kGPIO_InterruptEitherEdge);
    NVIC_ClearPendingIRQ(APP_ECHO_IRQn);
    EnableIRQ(APP_ECHO_IRQn);
#else
    /* El pin pasa a la funcion CT_INPn y el INPUTMUX la lleva al canal de captura 0 de CTIMER1 */
    (void)inCfg;
    APP_ECHO_PORT->PCR[APP_ECHO_PIN] = PORT_PCR_MUX(APP_ECHO_ALT) | PORT_PCR_IBE(1U) | PORT_PCR_PE(1U) | PORT_PCR_PS(0U);

    INPUTMUX_Init(INPUTMUX0);
    INPUTMUX_AttachSignal(INPUTMUX0, 0U,
                          (inputmux_connection_t)((uint32_t)kINPUTMUX_CtimerInp0ToTimer1Captsel + APP_ECHO_CT_INP));

    CTIMER_SetupCapture(SONAR_TIMER, kCTIMER_Capture_0, kCTIMER_Capture_BothEdge, true);
    CTIMER_ClearStatusFlags(SONAR_TIMER, (uint32_t)kCTIMER_Capture0Flag);
    NVIC_ClearPendingIRQ(CTIMER1_IRQn);
    EnableIRQ(CTIMER1_IRQn);
#endif

    CTIMER_StartTimer(SONAR_TIMER);
}

void Sonar_Service(uint32_t nowMs, int32_t tempCentiC)
{
    if (s_testHold)
    {
        return;
    }

    if (s_state == ST_IDLE)
    {
        if (Time_Due(nowMs, &s_lastTrigMs, SONAR_PERIOD_MS))
        {
            s_startMs = nowMs;
            s_state = ST_WAIT_RISE;
            Trig_Pulse();
        }
    }
    else if (s_state == ST_DONE)
    {
        uint32_t pulse = (uint32_t)(s_t1 - s_t0);
        int32_t c100 = 33130 + ((tempCentiC * 606) / 1000);   /* velocidad del sonido x100 (m/s) */

        s_pulseUs = pulse;
        if ((pulse < SONAR_MIN_US) || (pulse > SONAR_MAX_US))
        {
            s_rangeErr++;
        }
        else
        {
            s_mm = (pulse * (uint32_t)c100) / 200000U;
            s_new = true;
        }
        s_state = ST_IDLE;
    }
    else
    {
        if ((uint32_t)(nowMs - s_startMs) > SONAR_MAX_WAIT_MS)
        {
            s_timeouts++;
            s_state = ST_IDLE;
        }
    }
}

bool Sonar_Take(uint32_t *mm)
{
    if (s_new)
    {
        s_new = false;
        *mm = s_mm;
        return true;
    }
    return false;
}

uint32_t Sonar_LastMm(void)
{
    return s_mm;
}

uint32_t Sonar_LastPulseUs(void)
{
    return s_pulseUs;
}

uint32_t Sonar_TimeoutCount(void)
{
    return s_timeouts;
}

uint32_t Sonar_RangeErrorCount(void)
{
    return s_rangeErr;
}

uint32_t Sonar_EdgeCount(void)
{
    return s_edges;
}

bool Sonar_EchoLevel(void)
{
    return (GPIO_PinRead(APP_ECHO_GPIO, APP_ECHO_PIN) != 0U);
}

void Sonar_TestTrig(bool level)
{
    s_testHold = true;
    s_state = ST_IDLE;
    GPIO_PinWrite(APP_TRIG_GPIO, APP_TRIG_PIN, level ? 1U : 0U);
}

void Sonar_TestExit(void)
{
    GPIO_PinWrite(APP_TRIG_GPIO, APP_TRIG_PIN, 0U);
    s_testHold = false;
}
