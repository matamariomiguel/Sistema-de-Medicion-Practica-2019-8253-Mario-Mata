#include <stdio.h>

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
#include "rgb_app.h"
#include "app_modes.h"
#include "app_proto.h"
#include "app_ui.h"

static bool s_tempNoticed = false;
static bool s_tmrNoticed = false;
#if (APP_SONAR_SELFTEST == 1U)
static bool s_selfWire = false;
static int32_t s_selfAlt = -1;
static uint32_t s_selfW = 0U;
#endif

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
    Rgb_Init();
    Motor_Init();
    Lcd_Init();
    Modes_Init();
    Proto_Init();
    Ui_Init();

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
    if (Modes_IsSim())
    {
        Uart_Printf("AVISO: DISTANCIA SIMULADA con el potenciometro (APP_SIM_DIST_FROM_POT=1)\r\n");
    }
    Uart_Printf("Teclas: A=MANUAL B=BARRIDO C=ALARMA D=FALLA, digitos+# = angulo, * = borrar/salir de FALLA\r\n");
    Uart_Printf("UART: MODE MAN|SCAN|ALARM, GOTO <deg>, MEAS, TEMP, STATUS, STOP, RESET\r\n");
#if (APP_SONAR_SELFTEST == 1U)
    /* El resultado se imprime unos segundos despues del arranque (ver App_Service),
       porque el terminal puede perder lo que se envia justo al reiniciar. */
    s_selfWire = Sonar_WiringCheck();
    s_selfAlt = Sonar_CaptureSelfTest(APP_SONAR_SELFTEST_US, &s_selfW);
#endif
}

void App_Service(uint32_t nowMs)
{
    Sonar_Service(nowMs, Temp_GetCentiC());
    if (APP_TEMP_REFRESH != 0U)
    {
        Temp_Service(nowMs);
    }
    Adc_Service(nowMs);
    Ir_Service(nowMs);
    Lcd_Service(nowMs);
    Dac_ToneService(nowMs);

    if (Sw2_Service(nowMs))
    {
        Modes_Fault("SW2");
    }

    Modes_Service(nowMs);
    Proto_Service(nowMs);
    Ui_Service(nowMs);

    if ((!s_tempNoticed) && (Time_Elapsed(nowMs, 0U) >= 1500U))
    {
        s_tempNoticed = true;
        if (!Temp_IsValid())
        {
            Uart_Printf("AVISO: temperatura no disponible, usando %d C por defecto\r\n",
                        (int)APP_TEMP_FALLBACK_C);
        }
    }

    if ((!s_tmrNoticed) && (Time_Elapsed(nowMs, 0U) >= 2500U))
    {
        s_tmrNoticed = true;
        Uart_Printf("TMR-01: ECHO medido por %s, pin ECHO ALT=%lu\r\n",
                    Sonar_HwCapture() ? "captura de hardware (CTIMER1)" : "interrupcion de GPIO",
                    (unsigned long)Sonar_EchoAlt());
#if (APP_SONAR_SELFTEST == 1U)
        Uart_Printf("TMR-01: puente TRIG-ECHO por GPIO: %s; ECHO leido con TRIG=1: %lu, con TRIG=0: %lu; ALT con flancos (mascara hex): 0x%lX\r\n",
                    s_selfWire ? "DETECTADO" : "NO DETECTADO",
                    (unsigned long)(Sonar_WiringLevels() & 1U),
                    (unsigned long)((Sonar_WiringLevels() >> 1) & 1U),
                    (unsigned long)Sonar_SelfTestEdges());
        if (s_selfAlt >= 0)
        {
            Uart_Printf("TMR-01: autotest OK, ALT=%ld, ancho medido=%lu us (pulso de %lu us), interrupcion %s\r\n",
                        (long)s_selfAlt, (unsigned long)s_selfW, (unsigned long)APP_SONAR_SELFTEST_US,
                        Sonar_SelfTestIsrOk() ? "OK" : "NO DISPARO");
        }
        else
        {
            Uart_Printf("TMR-01: autotest SIN CAPTURA\r\n");
        }
#endif
    }

    Uart_TxService();
}
