#include <stdio.h>
#include <stdlib.h>

#include "app_core.h"
#include "app_config.h"
#include "app_params.h"
#include "app_time.h"
#include "tick_app.h"
#include "uart_app.h"
#include "sw2_app.h"
#include "temp_app.h"
#include "sonar_app.h"
#include "keypad_app.h"
#include "lcd_app.h"
#include "motor_app.h"
#include "ir_app.h"
#include "adc_app.h"
#include "dac_app.h"

/* ---- Estado de la aplicacion ---- */
static uint32_t s_lastPrint = 0U;
static uint32_t s_lastDiag  = 0U;
static uint32_t s_lastLcd   = 0U;
static uint32_t s_lastDac   = 0U;
static uint32_t s_mm        = 0U;
static bool     s_haveDist  = false;
static char     s_entry[5]  = {0};
static uint32_t s_entryLen  = 0U;

/* ---- Pasos internos ---- */
static void HandleKey(char k)
{
    if ((k >= '0') && (k <= '9'))
    {
        if (s_entryLen < 3U)
        {
            s_entry[s_entryLen] = k;
            s_entryLen++;
            s_entry[s_entryLen] = '\0';
        }
    }
    else if (k == '*')
    {
        s_entryLen = 0U;
        s_entry[0] = '\0';
    }
    else if (k == '#')
    {
        if (s_entryLen > 0U)
        {
            uint32_t deg = (uint32_t)atoi(s_entry);
            if (Motor_GoToDeg(deg))
            {
                Uart_Printf("GOTO %lu: OK\r\n", (unsigned long)deg);
            }
            else
            {
                Uart_Printf("ERR 2: angulo fuera de rango (0 a 180)\r\n");
            }
        }
        s_entryLen = 0U;
        s_entry[0] = '\0';
    }
    else if (k == 'A')
    {
        (void)Motor_GoToDeg(0U);
        Uart_Printf("GOTO 0: OK\r\n");
    }
    else if (k == 'B')
    {
        (void)Motor_GoToDeg(90U);
        Uart_Printf("GOTO 90: OK\r\n");
    }
    else if (k == 'C')
    {
        (void)Motor_GoToDeg(180U);
        Uart_Printf("GOTO 180: OK\r\n");
    }
    else if (k == 'D')
    {
        Motor_StopNow();
        Uart_Printf("MOTOR: detenido (tecla D)\r\n");
    }
    else
    {
        /* sin accion */
    }
}

static void PrintStatus(void)
{
    uint32_t a10 = Motor_AngleDeg10();

    if (s_haveDist)
    {
        Uart_Printf("ang=%lu.%lu  mueve=%d  dist=%lu.%lu  ir=%d\r\n",
                    (unsigned long)(a10 / 10U), (unsigned long)(a10 % 10U),
                    (int)Motor_IsMoving(),
                    (unsigned long)(s_mm / 10U), (unsigned long)(s_mm % 10U),
                    (int)Ir_Detected());
    }
    else
    {
        Uart_Printf("ang=%lu.%lu  mueve=%d  dist=---  ir=%d\r\n",
                    (unsigned long)(a10 / 10U), (unsigned long)(a10 % 10U),
                    (int)Motor_IsMoving(), (int)Ir_Detected());
    }
}

static void PrintSonarDiag(void)
{
    Uart_Printf("SONAR: bordes=%lu nivel=%d sin_eco=%lu rango=%lu pulso=%luus\r\n",
                (unsigned long)Sonar_EdgeCount(),
                (int)Sonar_EchoLevel(),
                (unsigned long)Sonar_TimeoutCount(),
                (unsigned long)Sonar_RangeErrorCount(),
                (unsigned long)Sonar_LastPulseUs());
    Uart_Printf("ADC: prom=%lu mV  umbral=%lu cm  DAC=%lu mV\r\n",
                (unsigned long)Adc_Millivolts(),
                (unsigned long)Adc_ThresholdCm(),
                (unsigned long)Dac_Millivolts());
}

static void UpdateLcd(void)
{
    char l0[17];
    char l1[17];
    uint32_t a10 = Motor_AngleDeg10();

    (void)snprintf(l0, sizeof(l0), "ANG:%3lu.%lu IN:%-3s",
                   (unsigned long)(a10 / 10U), (unsigned long)(a10 % 10U), s_entry);
    if (s_haveDist)
    {
        (void)snprintf(l1, sizeof(l1), "D:%lu.%lucm IR:%d",
                       (unsigned long)(s_mm / 10U), (unsigned long)(s_mm % 10U),
                       (int)Ir_Detected());
    }
    else
    {
        (void)snprintf(l1, sizeof(l1), "D:---.-cm IR:%d", (int)Ir_Detected());
    }
    (void)Lcd_Print(0U, l0);
    (void)Lcd_Print(1U, l1);
}

/* ---- API ---- */
void App_Init(void)
{
    uint32_t clk;
    bool tempOk;

    clk = Tick_Init();
    Uart_Init();
    Sw2_Init();
    tempOk = Temp_Init();
    Sonar_Init();
    Keypad_Init();
    Ir_Init();
    Adc_Init();
    Dac_Init();
    Motor_Init();
    Lcd_Init();

    Uart_Printf("SonarStep: CTIMER0=%lu Hz\r\n", (unsigned long)clk);
    Uart_Printf("I2C P3T1755: %s\r\n", tempOk ? "responde" : "SIN RESPUESTA");
    if (Lcd_Address() != 0U)
    {
        Uart_Printf("LCD I2C: responde en 0x%02X\r\n", (unsigned)Lcd_Address());
    }
    else
    {
        Uart_Printf("LCD I2C: NO RESPONDE (revisa SDA/SCL, GND y 5V)\r\n");
    }
    Uart_Printf("Teclas: digitos + # = ir a ese angulo (0-180), * = borrar, "
                "A=0, B=90, C=180, D=parar. SW2 detiene el motor.\r\n");
}

void App_Service(uint32_t nowMs)
{
    uint32_t m;

    /* Temp_Service(nowMs);  desactivado: comparte bus con la LCD */
    Sonar_Service(nowMs, Temp_GetCentiC());
    Lcd_Service(nowMs);
    Ir_Service(nowMs);
    Adc_Service(nowMs);
    Dac_ToneService(nowMs);

    if (Sonar_Take(&m))
    {
        s_mm = m;
        s_haveDist = true;
    }

    /* PRUEBA: el DAC sigue al umbral del potenciometro (1.0 V = 100 cm), cada 100 ms */
    if (Time_Due(nowMs, &s_lastDac, 100U))
    {
        Dac_SetDistanceCm(s_haveDist ? ((s_mm + 5U) / 10U) : Adc_ThresholdCm());
    }

    if (Motor_TakeArrived())
    {
        uint32_t a10 = Motor_AngleDeg10();
        Uart_Printf("MOTOR: llego a %lu.%lu grados (pasos=%ld)\r\n",
                    (unsigned long)(a10 / 10U), (unsigned long)(a10 % 10U),
                    (long)Motor_PositionSteps());
    }

    if (Ir_TakeChanged())
    {
        Uart_Printf("IR: %s (cambios=%lu)\r\n",
                    Ir_Detected() ? "OBJETO detectado" : "libre",
                    (unsigned long)Ir_ChangeCount());
        /* PRUEBA: tono mientras el IR detecta */
        if (Ir_Detected())
        {
            Dac_ToneStart();
        }
        else
        {
            Dac_ToneStop();
        }
    }

    if (Keypad_Service(nowMs))
    {
        HandleKey(Keypad_LastKey());
    }

    if (Sw2_Service(nowMs))
    {
        uint32_t a10 = Motor_AngleDeg10();
        Uart_Printf("SW2 #%lu: motor detenido en %lu.%lu grados\r\n",
                    (unsigned long)Sw2_Count(),
                    (unsigned long)(a10 / 10U), (unsigned long)(a10 % 10U));
    }

    if (Time_Due(nowMs, &s_lastPrint, 500U))  { PrintStatus(); }
    if (Time_Due(nowMs, &s_lastDiag, 2000U))  { PrintSonarDiag(); }
    if (Time_Due(nowMs, &s_lastLcd, 250U))    { UpdateLcd(); }

    Uart_TxService();
}
