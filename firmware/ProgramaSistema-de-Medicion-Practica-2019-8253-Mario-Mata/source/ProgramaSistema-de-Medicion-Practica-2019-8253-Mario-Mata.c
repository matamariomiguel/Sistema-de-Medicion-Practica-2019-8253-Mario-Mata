#include <stdio.h>

#include "board.h"
#include "peripherals.h"
#include "pin_mux.h"
#include "clock_config.h"

#include "app_config.h"
#include "app_time.h"
#include "tick_app.h"
#include "uart_app.h"
#include "sw2_app.h"
#include "temp_app.h"
#include "sonar_app.h"
#include "keypad_app.h"
#include "adc_app.h"
#include "dac_app.h"
#include "lcd_app.h"
#include "motor_app.h"

int main(void)
{
    uint32_t last = 0U;
    uint32_t lastPrint = 0U;
    uint32_t lastAdc = 0U;
    uint32_t lastLcd = 0U;
    uint32_t mm = 0U;
    bool     haveDist = false;
    char     lastKey = '-';
    uint32_t clk;
    bool     tempOk;

    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitBootPeripherals();
    BOARD_InitDebugConsole();

    clk = Tick_Init();
    Uart_Init();
    Sw2_Init();
    tempOk = Temp_Init();
    Sonar_Init();
    Keypad_Init();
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
    Uart_Printf("Teclas: A/B/C=motor, 0-9=DAC, *=TRIG alto, #=TRIG bajo, D=salir prueba sonar. SW2 detiene el motor.\r\n");

    while (1)
    {
        uint32_t now = Tick_GetMs();
        uint32_t m;
        uint8_t b;

        /* Temp_Service(now);  desactivado para que no interrumpa a la LCD en el mismo bus */
        Sonar_Service(now, Temp_GetCentiC());
        Adc_Service(now);
        Motor_Service(now);
        Lcd_Service(now);

        if (Sonar_Take(&m))
        {
            mm = m;
            haveDist = true;
        }

        if (Keypad_Service(now))
        {
            char k = Keypad_LastKey();
            lastKey = k;
            Uart_Printf("TECLA: %c  (total=%lu)\r\n", k, (unsigned long)Keypad_PressCount());
            if ((k >= '0') && (k <= '9'))
            {
                Dac_SetMillivolts((uint32_t)(k - '0') * 330U);
                Uart_Printf("DAC=%lu mV\r\n", (unsigned long)Dac_Millivolts());
            }
            else if (k == 'A')
            {
                Motor_Start(1);
                Uart_Printf("MOTOR: adelante\r\n");
            }
            else if (k == 'B')
            {
                Motor_Start(-1);
                Uart_Printf("MOTOR: atras\r\n");
            }
            else if (k == 'C')
            {
                Motor_Stop();
                Uart_Printf("MOTOR: detenido (tecla C)\r\n");
            }
            else if (k == '*')
            {
                Sonar_TestTrig(true);
                Uart_Printf("PRUEBA TRIG=1  ECHO nivel=%u  bordes=%lu\r\n",
                            (unsigned)Sonar_EchoLevel(), (unsigned long)Sonar_EdgeCount());
            }
            else if (k == '#')
            {
                Sonar_TestTrig(false);
                Uart_Printf("PRUEBA TRIG=0  ECHO nivel=%u  bordes=%lu\r\n",
                            (unsigned)Sonar_EchoLevel(), (unsigned long)Sonar_EdgeCount());
            }
            else if (k == 'D')
            {
                Sonar_TestExit();
                Uart_Printf("PRUEBA terminada: el sonar vuelve a medir\r\n");
            }
            else
            {
                /* otras teclas: sin accion */
            }
        }

        if (Sw2_Service(now))
        {
            Motor_Stop();
            Uart_Printf("SW2 #%lu: motor detenido\r\n", (unsigned long)Sw2_Count());
        }

        if (Time_Due(now, &lastLcd, 500U))
        {
            char l0[20];
            char l1[20];
            int32_t st = Motor_State();
            char sc = (st > 0) ? 'F' : ((st < 0) ? 'R' : 'S');

            (void)snprintf(l0, sizeof(l0), "ADC=%4lu mV M=%c", (unsigned long)Adc_Millivolts(), sc);
            if (haveDist)
            {
                (void)snprintf(l1, sizeof(l1), "D=%lu.%lucm K=%c",
                               (unsigned long)(mm / 10U), (unsigned long)(mm % 10U), lastKey);
            }
            else
            {
                (void)snprintf(l1, sizeof(l1), "DAC=%4lu K=%c",
                               (unsigned long)Dac_Millivolts(), lastKey);
            }
            (void)Lcd_Print(0U, l0);
            (void)Lcd_Print(1U, l1);
        }

        if (Time_Due(now, &last, 1000U))
        {
            Uart_Printf("ms=%lu  lcd_err=%lu  pasos=%lu\r\n",
                        (unsigned long)now, (unsigned long)Lcd_ErrorCount(), (unsigned long)Motor_Steps());
        }

        if (Time_Due(now, &lastAdc, 500U))
        {
            Uart_Printf("ADC=%lu mV  (raw=%lu)\r\n",
                        (unsigned long)Adc_Millivolts(), (unsigned long)Adc_Raw());
        }

        if (Time_Due(now, &lastPrint, 2000U))
        {
            if (haveDist)
            {
                Uart_Printf("D=%lu.%lu cm  pulso=%lu us  sin_eco=%lu  fuera_rango=%lu  bordes=%lu  nivel=%u\r\n",
                            (unsigned long)(mm / 10U), (unsigned long)(mm % 10U),
                            (unsigned long)Sonar_LastPulseUs(),
                            (unsigned long)Sonar_TimeoutCount(),
                            (unsigned long)Sonar_RangeErrorCount(),
                            (unsigned long)Sonar_EdgeCount(),
                            (unsigned)Sonar_EchoLevel());
            }
            else
            {
                Uart_Printf("D=--  sin_eco=%lu  fuera_rango=%lu  bordes=%lu  nivel=%u\r\n",
                            (unsigned long)Sonar_TimeoutCount(),
                            (unsigned long)Sonar_RangeErrorCount(),
                            (unsigned long)Sonar_EdgeCount(),
                            (unsigned)Sonar_EchoLevel());
            }
        }

        {
            uint8_t rb;
            while (Uart_ReadByte(&rb))
            {
                char s[2] = { (char)rb, '\0' };
                Uart_Puts(s);
            }
        }
        Uart_TxService();
    }
}
