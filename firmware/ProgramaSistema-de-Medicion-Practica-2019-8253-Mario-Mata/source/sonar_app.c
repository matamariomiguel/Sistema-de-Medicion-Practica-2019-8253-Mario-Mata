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

/* ---------------------------------------------------------------------------
   Modo de medicion del ECHO (se fijan aqui, no en app_config.h)
   SONAR_HW_CAPTURE = 1: captura por hardware (TMR-01). CTIMER1 corre a 1 MHz y
                         guarda el valor del contador en CR0 (flanco de subida) y en
                         CR1 (flanco de bajada) sin que el software intervenga.
   SONAR_HW_CAPTURE = 0: interrupcion de GPIO en ambos flancos (modo de respaldo).
   --------------------------------------------------------------------------- */
#define SONAR_HW_CAPTURE     1U
#define SONAR_CT_INP         17U   /* P3_1 = CT_INP17 (tabla de ConfigTools > Pins) */
#define SONAR_ALT_DEFAULT    4U    /* ALT de P3_1 para CT_INP17; el autotest lo confirma */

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

static uint32_t s_alt = SONAR_ALT_DEFAULT;
static uint32_t s_lastTrigMs = 0U;
static uint32_t s_startMs = 0U;
static uint32_t s_mm = 0U;
static uint32_t s_pulseUs = 0U;
static uint32_t s_timeouts = 0U;
static uint32_t s_rangeErr = 0U;
static bool     s_new = false;
static bool     s_testHold = false;
static uint32_t s_selfEdges = 0U;   /* mascara de ALT que llevaron flancos al CTIMER */
static bool     s_selfIsrOk = false;
static uint32_t s_wireLevels = 0U;   /* bit0: ECHO con TRIG=1, bit1: ECHO con TRIG=0 */

/* Maquina de estados comun a los dos modos. t0 = subida, t1 = bajada. */
static void Sonar_Rise(uint32_t t)
{
    s_edges++;
    if (s_state == ST_WAIT_RISE)
    {
        s_t0 = t;
        s_state = ST_WAIT_FALL;
    }
}

static void Sonar_Fall(uint32_t t)
{
    s_edges++;
    if (s_state == ST_WAIT_FALL)
    {
        s_t1 = t;
        s_state = ST_DONE;
    }
}

#if (SONAR_HW_CAPTURE == 1U)

/* Captura por hardware: la ISR solo copia CR0 y CR1; el valor ya lo fijo el hardware. */
void CTIMER1_IRQHandler(void)
{
    uint32_t ir = SONAR_TIMER->IR;

    if ((ir & CTIMER_IR_CR0INT_MASK) != 0U)
    {
        SONAR_TIMER->IR = CTIMER_IR_CR0INT_MASK;
        Sonar_Rise(SONAR_TIMER->CR[0]);
    }
    if ((ir & CTIMER_IR_CR1INT_MASK) != 0U)
    {
        SONAR_TIMER->IR = CTIMER_IR_CR1INT_MASK;
        Sonar_Fall(SONAR_TIMER->CR[1]);
    }
    SDK_ISR_EXIT_BARRIER;
}

#else

void APP_ECHO_IRQHandler(void)
{
    uint32_t mask = (1UL << APP_ECHO_PIN);
    uint32_t flags = GPIO_GpioGetInterruptFlags(APP_ECHO_GPIO);

    if ((flags & mask) != 0U)
    {
        uint32_t t = SONAR_TIMER->TC;
        GPIO_GpioClearInterruptFlags(APP_ECHO_GPIO, mask);
        if (s_state == ST_WAIT_RISE)
        {
            Sonar_Rise(t);
        }
        else
        {
            Sonar_Fall(t);
        }
    }
    SDK_ISR_EXIT_BARRIER;
}

#endif

static void Trig_PulseUs(uint32_t us)
{
    uint32_t t0;

    GPIO_PinWrite(APP_TRIG_GPIO, APP_TRIG_PIN, 1U);
    t0 = SONAR_TIMER->TC;
    while ((uint32_t)(SONAR_TIMER->TC - t0) < us)
    {
    }
    GPIO_PinWrite(APP_TRIG_GPIO, APP_TRIG_PIN, 0U);
}

static void Echo_SetPin(uint32_t alt)
{
    APP_ECHO_PORT->PCR[APP_ECHO_PIN] = PORT_PCR_MUX(alt) | PORT_PCR_IBE(1U) | PORT_PCR_PE(1U) | PORT_PCR_PS(0U);
}

void Sonar_Init(void)
{
    ctimer_config_t cfg;
    gpio_pin_config_t outCfg;
#if (SONAR_HW_CAPTURE == 0U)
    gpio_pin_config_t inCfg;
#endif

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

    /* ---- Pin ECHO ---- */
    CLOCK_EnableClock(APP_ECHO_PORT_CLK);
    CLOCK_EnableClock(APP_ECHO_GPIO_CLK);
    RESET_ReleasePeripheralReset(APP_ECHO_PORT_RST);
    RESET_ReleasePeripheralReset(APP_ECHO_GPIO_RST);

#if (SONAR_HW_CAPTURE == 1U)
    /* El pin entra al CTIMER1 como CT_INPn; INPUTMUX lo lleva a CAPTSEL0 y CAPTSEL1 */
    INPUTMUX_Init(INPUTMUX0);
    INPUTMUX_AttachSignal(INPUTMUX0, 0U,
        (inputmux_connection_t)((uint32_t)kINPUTMUX_CtimerInp0ToTimer1Captsel + SONAR_CT_INP));
    INPUTMUX_AttachSignal(INPUTMUX0, 1U,
        (inputmux_connection_t)((uint32_t)kINPUTMUX_CtimerInp0ToTimer1Captsel + SONAR_CT_INP));

    Echo_SetPin(s_alt);

    /* Canal 0: flanco de subida. Canal 1: flanco de bajada. Ambos con interrupcion. */
    CTIMER_SetupCapture(SONAR_TIMER, kCTIMER_Capture_0, kCTIMER_Capture_RiseEdge, true);
    CTIMER_SetupCapture(SONAR_TIMER, kCTIMER_Capture_1, kCTIMER_Capture_FallEdge, true);
    NVIC_ClearPendingIRQ(CTIMER1_IRQn);
    EnableIRQ(CTIMER1_IRQn);
#else
    Echo_SetPin(0U);
    inCfg.pinDirection = kGPIO_DigitalInput;
    inCfg.outputLogic = 0U;
    GPIO_PinInit(APP_ECHO_GPIO, APP_ECHO_PIN, &inCfg);

    GPIO_GpioClearInterruptFlags(APP_ECHO_GPIO, (1UL << APP_ECHO_PIN));
    GPIO_SetPinInterruptConfig(APP_ECHO_GPIO, APP_ECHO_PIN, kGPIO_InterruptEitherEdge);
    NVIC_ClearPendingIRQ(APP_ECHO_IRQn);
    EnableIRQ(APP_ECHO_IRQn);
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
            Trig_PulseUs(SONAR_TRIG_US);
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

bool Sonar_HwCapture(void)
{
    return (SONAR_HW_CAPTURE == 1U);
}

uint32_t Sonar_EchoAlt(void)
{
    return s_alt;
}

int32_t Sonar_CaptureSelfTest(uint32_t pulseUs, uint32_t *measuredUs)
{
#if (SONAR_HW_CAPTURE == 1U)
    const uint32_t flagsMask = CTIMER_IR_CR0INT_MASK | CTIMER_IR_CR1INT_MASK;
    uint32_t alt;
    uint32_t t0;
    int32_t found = -1;

    if (pulseUs > 900U)
    {
        pulseUs = 900U;      /* nunca mas de 1 ms bloqueado */
    }
    *measuredUs = 0U;
    s_selfEdges = 0U;
    s_selfIsrOk = false;
    s_testHold = true;

    /* Fase 1: se mira directamente el hardware de captura (sin interrupcion) en cada ALT */
    DisableIRQ(CTIMER1_IRQn);
    for (alt = 1U; alt <= 15U; alt++)
    {
        uint32_t ir;

        Echo_SetPin(alt);
        SONAR_TIMER->IR = flagsMask;
        Trig_PulseUs(pulseUs);
        ir = SONAR_TIMER->IR;

        if ((ir & flagsMask) != 0U)
        {
            s_selfEdges |= (1UL << alt);     /* este ALT si llevo flancos al CTIMER */
        }
        if ((ir & flagsMask) == flagsMask)
        {
            uint32_t w = (uint32_t)(SONAR_TIMER->CR[1] - SONAR_TIMER->CR[0]);
            uint32_t diff = (w > pulseUs) ? (w - pulseUs) : (pulseUs - w);

            if (diff <= 3U)
            {
                s_alt = alt;
                *measuredUs = w;
                found = (int32_t)alt;
                break;
            }
        }
    }
    SONAR_TIMER->IR = flagsMask;

    /* Fase 2: con el ALT encontrado se comprueba que la interrupcion tambien funciona */
    if (found >= 0)
    {
        NVIC_ClearPendingIRQ(CTIMER1_IRQn);
        EnableIRQ(CTIMER1_IRQn);
        s_state = ST_WAIT_RISE;
        Trig_PulseUs(pulseUs);
        t0 = SONAR_TIMER->TC;
        while ((s_state != ST_DONE) && ((uint32_t)(SONAR_TIMER->TC - t0) < 200U))
        {
        }
        s_selfIsrOk = (s_state == ST_DONE);
    }
    else
    {
        Echo_SetPin(s_alt);
        EnableIRQ(CTIMER1_IRQn);
    }

    GPIO_PinWrite(APP_TRIG_GPIO, APP_TRIG_PIN, 0U);
    s_state = ST_IDLE;
    s_testHold = false;
    return found;
#else
    (void)pulseUs;
    *measuredUs = 0U;
    return -1;
#endif
}

bool Sonar_WiringCheck(void)
{
    gpio_pin_config_t inCfg;
    uint32_t t0;
    bool hi;
    bool lo;

    s_testHold = true;
    Echo_SetPin(0U);
    inCfg.pinDirection = kGPIO_DigitalInput;
    inCfg.outputLogic = 0U;
    GPIO_PinInit(APP_ECHO_GPIO, APP_ECHO_PIN, &inCfg);

    GPIO_PinWrite(APP_TRIG_GPIO, APP_TRIG_PIN, 1U);
    t0 = SONAR_TIMER->TC;
    while ((uint32_t)(SONAR_TIMER->TC - t0) < 50U)
    {
    }
    hi = (GPIO_PinRead(APP_ECHO_GPIO, APP_ECHO_PIN) != 0U);

    GPIO_PinWrite(APP_TRIG_GPIO, APP_TRIG_PIN, 0U);
    t0 = SONAR_TIMER->TC;
    while ((uint32_t)(SONAR_TIMER->TC - t0) < 50U)
    {
    }
    lo = (GPIO_PinRead(APP_ECHO_GPIO, APP_ECHO_PIN) == 0U);
    s_wireLevels = (hi ? 1U : 0U) | (lo ? 0U : 2U);

    Echo_SetPin(s_alt);
    s_testHold = false;
    return (hi && lo);
}

uint32_t Sonar_WiringLevels(void)
{
    return s_wireLevels;
}

uint32_t Sonar_SelfTestEdges(void)
{
    return s_selfEdges;
}

bool Sonar_SelfTestIsrOk(void)
{
    return s_selfIsrOk;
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
