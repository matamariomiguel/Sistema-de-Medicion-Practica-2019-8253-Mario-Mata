#include <stdint.h>
#include <stdbool.h>

#include "fsl_device_registers.h"
#include "fsl_clock.h"
#include "fsl_reset.h"
#include "fsl_lpadc.h"

#include "app_config.h"
#include "app_time.h"
#include "adc_app.h"

#define ADC_CMD_ID     1U
#define ADC_PERIOD_MS  100U
#define ADC_VREF_MV    3300U

static uint32_t s_lastMs = 0U;
static bool     s_pending = false;
static uint32_t s_raw = 0U;

void Adc_Init(void)
{
    lpadc_config_t cfg;
    lpadc_conv_command_config_t cmd;
    lpadc_conv_trigger_config_t trig;

    CLOCK_EnableClock(kCLOCK_GatePORT1);
    PORT1->PCR[10] = PORT_PCR_MUX(0U);        /* P1_10 analogico */

    CLOCK_SetClockDiv(kCLOCK_DivADC1, 1U);
    CLOCK_AttachClk(kFRO12M_to_ADC1);
    CLOCK_EnableClock(kCLOCK_GateADC1);
    RESET_ReleasePeripheralReset(kADC1_RST_SHIFT_RSTn);

    LPADC_GetDefaultConfig(&cfg);
    cfg.enableAnalogPreliminary = true;
    LPADC_Init(ADC1, &cfg);
    LPADC_DoAutoCalibration(ADC1);

    LPADC_GetDefaultConvCommandConfig(&cmd);
    cmd.channelNumber = APP_ADC_CHANNEL;
    cmd.conversionResolutionMode = kLPADC_ConversionResolutionHigh;   /* 16 bits */
    LPADC_SetConvCommandConfig(ADC1, ADC_CMD_ID, &cmd);

    LPADC_GetDefaultConvTriggerConfig(&trig);
    trig.targetCommandId = ADC_CMD_ID;
    trig.enableHardwareTrigger = false;
    LPADC_SetConvTriggerConfig(ADC1, 0U, &trig);
}

void Adc_Service(uint32_t nowMs)
{
    lpadc_conv_result_t res;

    if (s_pending)
    {
        if (LPADC_GetConvResult(ADC1, &res))
        {
            s_raw = (uint32_t)res.convValue;
            s_pending = false;
        }
    }
    else if (Time_Due(nowMs, &s_lastMs, ADC_PERIOD_MS))
    {
        LPADC_DoSoftwareTrigger(ADC1, 1U);
        s_pending = true;
    }
}

uint32_t Adc_Raw(void)
{
    return s_raw;
}

uint32_t Adc_Millivolts(void)
{
    return (s_raw * ADC_VREF_MV) / 65535U;
}
