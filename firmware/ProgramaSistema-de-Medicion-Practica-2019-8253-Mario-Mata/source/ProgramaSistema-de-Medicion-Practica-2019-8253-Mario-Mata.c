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

int main(void)
{
    uint32_t last = 0U;
    uint32_t lastPrint = 0U;
    uint32_t mm = 0U;
    bool     haveDist = false;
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

    Uart_Printf("SonarStep: CTIMER0=%lu Hz\r\n", (unsigned long)clk);
    Uart_Printf("I2C P3T1755: %s\r\n", tempOk ? "responde" : "SIN RESPUESTA");

    while (1)
    {
        uint32_t now = Tick_GetMs();
        uint32_t m;
        uint8_t b;

        Temp_Service(now);
        Sonar_Service(now, Temp_GetCentiC());

        if (Sonar_Take(&m))
        {
            mm = m;
            haveDist = true;
        }

        if (Time_Due(now, &last, 1000U))
        {
            Uart_Printf("ms=%lu\r\n", (unsigned long)now);
        }

        if (Time_Due(now, &lastPrint, 500U))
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

        if (Sw2_Service(now))
        {
            Uart_Printf("SW2 #%lu\r\n", (unsigned long)Sw2_Count());
        }

        while (Uart_ReadByte(&b))
        {
            char s[2] = { (char)b, '\0' };
            Uart_Puts(s);
        }
        Uart_TxService();
    }
}
