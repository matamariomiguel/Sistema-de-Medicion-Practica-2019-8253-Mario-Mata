#include "rgb_app.h"
#include "app_config.h"
#include "app_params.h"
#include "fsl_gpio.h"
#include "fsl_clock.h"
#include "fsl_reset.h"

static void Write(uint32_t pin, bool on)
{
    bool level = (APP_RGB_ACTIVE_LOW != 0U) ? !on : on;
    GPIO_PinWrite(APP_RGB_GPIO, pin, level ? 1U : 0U);
}

void Rgb_Init(void)
{
    gpio_pin_config_t cfg;

    CLOCK_EnableClock(kCLOCK_GatePORT3);
    CLOCK_EnableClock(kCLOCK_GateGPIO3);
    RESET_ReleasePeripheralReset(kPORT3_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kGPIO3_RST_SHIFT_RSTn);

    APP_RGB_PORT->PCR[APP_RGB_RED_PIN]   = PORT_PCR_MUX(0U);
    APP_RGB_PORT->PCR[APP_RGB_GREEN_PIN] = PORT_PCR_MUX(0U);
    APP_RGB_PORT->PCR[APP_RGB_BLUE_PIN]  = PORT_PCR_MUX(0U);

    cfg.pinDirection = kGPIO_DigitalOutput;
    cfg.outputLogic = (APP_RGB_ACTIVE_LOW != 0U) ? 1U : 0U;   /* apagado */
    GPIO_PinInit(APP_RGB_GPIO, APP_RGB_RED_PIN, &cfg);
    GPIO_PinInit(APP_RGB_GPIO, APP_RGB_GREEN_PIN, &cfg);
    GPIO_PinInit(APP_RGB_GPIO, APP_RGB_BLUE_PIN, &cfg);
}

void Rgb_Set(bool red, bool green, bool blue)
{
    Write(APP_RGB_RED_PIN, red);
    Write(APP_RGB_GREEN_PIN, green);
    Write(APP_RGB_BLUE_PIN, blue);
}
