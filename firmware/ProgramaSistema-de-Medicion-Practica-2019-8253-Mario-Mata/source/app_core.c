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

    Uart_TxService();
}
