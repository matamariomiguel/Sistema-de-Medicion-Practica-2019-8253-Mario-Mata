#include <stdint.h>
#include <stdbool.h>

#include "fsl_device_registers.h"
#include "fsl_clock.h"
#include "fsl_reset.h"
#include "fsl_dac.h"

#include "app_params.h"
#include "app_time.h"
#include "dac_app.h"

#define DAC_VREF_MV   3300U
#define DAC_MAX_CODE  4095U     /* DAC de 12 bits */

static uint32_t s_levelMv = 0U;   /* nivel normal (proporcional a la distancia) */
static uint32_t s_outMv = 0U;     /* lo que realmente sale por el DAC */
static bool     s_toneOn = false;
static bool     s_toneHigh = false;
static uint32_t s_toneLast = 0U;
static bool     s_written = false;

static void Write(uint32_t mv)
{
    uint32_t code;

    if (mv > DAC_VREF_MV)
    {
        mv = DAC_VREF_MV;
    }
    if (s_written && (mv == s_outMv))
    {
        return;                      /* sin cambio: no tocar el DAC */
    }
    s_outMv = mv;
    s_written = true;
    code = (mv * DAC_MAX_CODE) / DAC_VREF_MV;
    DAC_SetData(DAC0, code);
}

void Dac_Init(void)
{
    dac_config_t cfg;

    DAC_GetDefaultConfig(&cfg);
    DAC_Init(DAC0, &cfg);
    DAC_Enable(DAC0, true);
    s_written = false;
    Dac_SetMillivolts(0U);
}

void Dac_SetMillivolts(uint32_t mv)
{
    if (mv > DAC_VREF_MV)
    {
        mv = DAC_VREF_MV;
    }
    s_levelMv = mv;
    if (!s_toneOn)
    {
        Write(mv);
    }
}

void Dac_SetDistanceCm(uint32_t cm)
{
    if (cm > APP_DAC_FULL_SCALE_CM)
    {
        cm = APP_DAC_FULL_SCALE_CM;
    }
    Dac_SetMillivolts((cm * APP_DAC_FULL_SCALE_MV) / APP_DAC_FULL_SCALE_CM);
}

uint32_t Dac_Millivolts(void)
{
    return s_outMv;
}

void Dac_ToneStart(void)
{
    s_toneOn = true;
    s_toneHigh = false;
    Write(0U);
}

void Dac_ToneStop(void)
{
    s_toneOn = false;
    Write(s_levelMv);
}

bool Dac_ToneActive(void)
{
    return s_toneOn;
}

void Dac_ToneService(uint32_t nowMs)
{
    if (!s_toneOn)
    {
        return;
    }
    if (Time_Elapsed(nowMs, s_toneLast) >= APP_TONE_HALF_MS)
    {
        s_toneLast = nowMs;
        s_toneHigh = !s_toneHigh;
        Write(s_toneHigh ? APP_TONE_HIGH_MV : 0U);
    }
}
