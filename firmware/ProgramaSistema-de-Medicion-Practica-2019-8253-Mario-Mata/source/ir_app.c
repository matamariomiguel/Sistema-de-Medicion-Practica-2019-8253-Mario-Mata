#include "ir_app.h"
#include "app_config.h"
#include "app_time.h"
#include "fsl_gpio.h"
#include "fsl_clock.h"
#include "fsl_reset.h"

static bool     s_stable    = false;   /* estado estable: true = objeto */
static bool     s_candidate = false;
static uint32_t s_since     = 0U;
static bool     s_changed   = false;
static uint32_t s_changes   = 0U;

void Ir_Init(void)
{
    gpio_pin_config_t cfg;

    CLOCK_EnableClock(APP_IR_PORT_CLK);
    CLOCK_EnableClock(APP_IR_GPIO_CLK);
    RESET_ReleasePeripheralReset(APP_IR_PORT_RST);
    RESET_ReleasePeripheralReset(APP_IR_GPIO_RST);

    /* GPIO, pull-up interno (el FC-51 es activo en bajo), buffer de entrada activo */
    APP_IR_PORT->PCR[APP_IR_PIN] = PORT_PCR_MUX(0U) | PORT_PCR_PE_MASK |
                                   PORT_PCR_PS_MASK | PORT_PCR_IBE_MASK;
    cfg.pinDirection = kGPIO_DigitalInput;
    cfg.outputLogic = 0U;
    GPIO_PinInit(APP_IR_GPIO, APP_IR_PIN, &cfg);

    s_stable = false;
    s_candidate = false;
    s_since = 0U;
    s_changed = false;
    s_changes = 0U;
}

void Ir_Service(uint32_t nowMs)
{
    bool raw = (GPIO_PinRead(APP_IR_GPIO, APP_IR_PIN) == 0U);

    if (raw != s_candidate)
    {
        s_candidate = raw;
        s_since = nowMs;
    }
    else if ((raw != s_stable) && (Time_Elapsed(nowMs, s_since) >= APP_KEY_DEBOUNCE_MS))
    {
        s_stable = raw;
        s_changed = true;
        s_changes++;
    }
    else
    {
        /* sin cambio */
    }
}

bool Ir_Detected(void)
{
    return s_stable;
}

bool Ir_TakeChanged(void)
{
    bool c = s_changed;
    s_changed = false;
    return c;
}

uint32_t Ir_ChangeCount(void)
{
    return s_changes;
}
