#include "board.h"
#include "peripherals.h"
#include "pin_mux.h"
#include "clock_config.h"
#include "fsl_debug_console.h"
#include "app_config.h"
#include "app_time.h"
#include "tick_app.h"
#include "uart_app.h"
#include "sw2_app.h"

int main(void)
{
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitBootPeripherals();
    BOARD_InitDebugConsole();

    uint32_t clk = Tick_Init();
    Uart_Init();
    Sw2_Init();
    Uart_Printf("\r\nSonarStep: CTIMER0=%lu Hz\r\n", (unsigned long)clk);

    uint32_t last = Tick_GetMs();

    for (;;)
    {
        uint32_t now = Tick_GetMs();
        uint8_t b;

        if (Time_Due(now, &last, 1000U))
        {
            Uart_Printf("ms=%lu\r\n", (unsigned long)now);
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
