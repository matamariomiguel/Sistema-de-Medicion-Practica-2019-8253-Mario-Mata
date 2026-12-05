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

int main(void)
{
    uint32_t last = 0U;
    uint32_t lastTemp = 0U;
    uint32_t clk;

    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitBootPeripherals();
    BOARD_InitDebugConsole();

    clk = Tick_Init();
    Uart_Init();
    Sw2_Init();
    bool tempOk = Temp_Init();

    Uart_Printf("SonarStep: CTIMER0=%lu Hz\r\n", (unsigned long)clk);
    Uart_Printf("I2C P3T1755: %s\r\n", tempOk ? "responde" : "SIN RESPUESTA");

    while (1)
    {
        uint32_t now = Tick_GetMs();
        uint8_t b;

        Temp_Service(now);

        if (Time_Due(now, &last, 1000U))
        {
            Uart_Printf("ms=%lu\r\n", (unsigned long)now);
        }
        if (Time_Due(now, &lastTemp, 2000U))
        {
            int32_t c = Temp_GetCentiC();
            int32_t a = (c < 0) ? -c : c;
            Uart_Printf("T=%s%ld.%02ld C  valida=%u  errores=%lu\r\n",
                        (c < 0) ? "-" : "",
                        (long)(a / 100), (long)(a % 100),
                        (unsigned)Temp_IsValid(),
                        (unsigned long)Temp_ErrorCount());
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
