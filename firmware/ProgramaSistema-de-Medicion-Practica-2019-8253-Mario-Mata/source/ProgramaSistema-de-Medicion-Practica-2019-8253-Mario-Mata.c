#include <stdio.h>
#include <stdlib.h>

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
#include "lcd_app.h"
#include "motor_app.h"

static void Show(uint8_t row, const char *t)
{
    char b[24];

    (void)snprintf(b, sizeof(b), "%-16.16s", t);
    (void)Lcd_Print(row, b);
}

static void GoTo(uint32_t deg)
{
    if (Motor_GoToDeg(deg))
    {
        Uart_Printf("GOTO %lu: OK\r\n", (unsigned long)deg);
    }
    else
    {
        Uart_Printf("ERR 2: angulo fuera de rango (0 a 180)\r\n");
    }
}

int main(void)
{
    uint32_t lastLcd = 0U;
    uint32_t lastBeat = 0U;
    uint32_t mm = 0U;
    bool     haveDist = false;
    char     buf[4] = "";
    uint8_t  len = 0U;
    uint32_t clk;
    bool     tempOk;
    uint8_t  b;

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
    Motor_Init();
    Lcd_Init();

    Uart_Printf("SonarStep: CTIMER0=%lu Hz\r\n", (unsigned long)clk);
    Uart_Printf("I2C P3T1755: %s\r\n", tempOk ? "responde" : "SIN RESPUESTA");
    Uart_Printf("Teclas: digitos+# = ir a ese angulo, * borra, A=0, B=90, C=180, D=parar. SW2 detiene el motor.\r\n");

    while (1)
    {
        uint32_t now = Tick_GetMs();
        uint32_t m;

        Sonar_Service(now, Temp_GetCentiC());
        Lcd_Service(now);

        if (Sonar_Take(&m))
        {
            mm = m;
            haveDist = true;
        }

        if (Keypad_Service(now))
        {
            char k = Keypad_LastKey();

            if ((k >= '0') && (k <= '9'))
            {
                if (len < 3U)
                {
                    buf[len] = k;
                    len++;
                    buf[len] = '\0';
                }
            }
            else if (k == '*')
            {
                len = 0U;
                buf[0] = '\0';
            }
            else if (k == '#')
            {
                if (len > 0U)
                {
                    GoTo((uint32_t)atoi(buf));
                }
                len = 0U;
                buf[0] = '\0';
            }
            else if (k == 'A')
            {
                GoTo(0U);
            }
            else if (k == 'B')
            {
                GoTo(90U);
            }
            else if (k == 'C')
            {
                GoTo(180U);
            }
            else if (k == 'D')
            {
                Motor_StopNow();
                Uart_Printf("MOTOR: detenido (tecla D)\r\n");
            }
            else
            {
                /* otras teclas sin accion */
            }
        }

        if (Motor_TakeArrived())
        {
            uint32_t a = Motor_AngleDeg10();
            Uart_Printf("MOTOR: llego a %lu.%lu grados (pasos=%ld)\r\n",
                        (unsigned long)(a / 10U), (unsigned long)(a % 10U),
                        (long)Motor_PositionSteps());
        }

        if (Sw2_Service(now))
        {
            uint32_t a = Motor_AngleDeg10();
            Uart_Printf("SW2 #%lu: motor detenido en %lu.%lu grados\r\n",
                        (unsigned long)Sw2_Count(),
                        (unsigned long)(a / 10U), (unsigned long)(a % 10U));
        }

        if (Time_Due(now, &lastLcd, 500U))
        {
            char t[24];
            uint32_t a = Motor_AngleDeg10();

            (void)snprintf(t, sizeof(t), "ANG:%3lu.%lu IN:%-3s",
                           (unsigned long)(a / 10U), (unsigned long)(a % 10U), buf);
            Show(0U, t);
            if (haveDist)
            {
                (void)snprintf(t, sizeof(t), "D:%lu.%lucm",
                               (unsigned long)(mm / 10U), (unsigned long)(mm % 10U));
            }
            else
            {
                (void)snprintf(t, sizeof(t), "D:---.-cm");
            }
            Show(1U, t);
        }

        if (Time_Due(now, &lastBeat, 1000U))
        {
            uint32_t a = Motor_AngleDeg10();

            if (haveDist)
            {
                Uart_Printf("ang=%lu.%lu  mueve=%u  dist=%lu.%lu cm\r\n",
                            (unsigned long)(a / 10U), (unsigned long)(a % 10U),
                            (unsigned)Motor_IsMoving(),
                            (unsigned long)(mm / 10U), (unsigned long)(mm % 10U));
            }
            else
            {
                Uart_Printf("ang=%lu.%lu  mueve=%u  dist=---\r\n",
                            (unsigned long)(a / 10U), (unsigned long)(a % 10U),
                            (unsigned)Motor_IsMoving());
            }
        }

        while (Uart_ReadByte(&b))
        {
            char s[2] = { (char)b, '\0' };
            Uart_Puts(s);
        }
        Uart_TxService();
    }
}
