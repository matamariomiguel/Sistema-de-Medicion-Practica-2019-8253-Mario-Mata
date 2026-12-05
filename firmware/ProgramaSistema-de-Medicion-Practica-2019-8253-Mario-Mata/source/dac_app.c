#include <stdint.h>

#include "fsl_device_registers.h"
#include "fsl_clock.h"
#include "fsl_reset.h"
#include "fsl_dac.h"

#include "dac_app.h"

#define DAC_VREF_MV   3300U
#define DAC_MAX_CODE  4095U     /* DAC de 12 bits */

static uint32_t s_mv = 0U;

void Dac_Init(void)
{
    dac_config_t cfg;

    DAC_GetDefaultConfig(&cfg);
    DAC_Init(DAC0, &cfg);
    DAC_Enable(DAC0, true);
    Dac_SetMillivolts(0U);
}

void Dac_SetMillivolts(uint32_t mv)
{
    uint32_t code;

    if (mv > DAC_VREF_MV)
    {
        mv = DAC_VREF_MV;
    }
    s_mv = mv;
    code = (mv * DAC_MAX_CODE) / DAC_VREF_MV;
    DAC_SetData(DAC0, code);
}

uint32_t Dac_Millivolts(void)
{
    return s_mv;
}
