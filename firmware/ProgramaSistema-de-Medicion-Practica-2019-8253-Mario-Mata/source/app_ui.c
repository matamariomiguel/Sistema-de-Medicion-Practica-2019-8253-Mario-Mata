#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "app_ui.h"
#include "app_params.h"
#include "app_time.h"
#include "app_modes.h"
#include "uart_app.h"
#include "keypad_app.h"
#include "lcd_app.h"
#include "motor_app.h"

#define ENTRY_MAX  3U
#define LCD_COLS   16U

static char     s_entry[ENTRY_MAX + 1U] = {0};
static uint32_t s_entryLen = 0U;
static uint32_t s_lastLcd = 0U;

static void ClearEntry(void)
{
    s_entryLen = 0U;
    s_entry[0] = '\0';
}

static void HandleKey(char k)
{
    app_mode_t m = Modes_Get();

    if (m == MODE_WELCOME)
    {
        return;
    }
    if (m == MODE_FAULT)
    {
        if (k == '*')
        {
            Modes_Reset();
        }
        return;
    }

    if ((k >= '0') && (k <= '9'))
    {
        if ((m == MODE_MANUAL) && (s_entryLen < ENTRY_MAX))
        {
            s_entry[s_entryLen] = k;
            s_entryLen++;
            s_entry[s_entryLen] = '\0';
        }
    }
    else if (k == '*')
    {
        ClearEntry();
    }
    else if (k == '#')
    {
        if ((m == MODE_MANUAL) && (s_entryLen > 0U))
        {
            uint32_t deg = (uint32_t)atoi(s_entry);
            int r = Modes_GoTo(deg);
            if (r == 0)
            {
                Uart_Printf("GOTO %lu: OK\r\n", (unsigned long)deg);
            }
            else
            {
                Uart_Printf("ERR %d\r\n", r);
            }
        }
        ClearEntry();
    }
    else if (k == 'A')
    {
        (void)Modes_Set(MODE_MANUAL);
        ClearEntry();
    }
    else if (k == 'B')
    {
        (void)Modes_Set(MODE_SCAN);
        ClearEntry();
    }
    else if (k == 'C')
    {
        (void)Modes_Set(MODE_ALARM);
        ClearEntry();
    }
    else if (k == 'D')
    {
        Modes_Fault("TECLA D");
        ClearEntry();
    }
    else
    {
        /* sin accion */
    }
}

static void Pad(char *s)
{
    size_t n = strlen(s);

    while (n < LCD_COLS)
    {
        s[n] = ' ';
        n++;
    }
    s[LCD_COLS] = '\0';
}

static void Render(void)
{
    char l0[48];
    char l1[48];
    char t[16];
    app_mode_t m = Modes_Get();
    uint32_t a10 = Motor_AngleDeg10();
    const char *name;

    if (m == MODE_WELCOME)
    {
        (void)Lcd_Print(0U, "SonarStep");
        (void)Lcd_Print(1U, "");
        return;
    }
    if (m == MODE_FAULT)
    {
        (void)snprintf(l0, sizeof(l0), "FALLA: %s", Modes_FaultReason());
        (void)snprintf(l1, sizeof(l1), "* o RESET: salir");
        Pad(l0);
        Pad(l1);
        (void)Lcd_Print(0U, l0);
        (void)Lcd_Print(1U, l1);
        return;
    }

    name = (m == MODE_MANUAL) ? "MAN" : ((m == MODE_SCAN) ? "SCAN" : "ALM");

    if ((m == MODE_MANUAL) && (s_entryLen > 0U))
    {
        (void)snprintf(l0, sizeof(l0), "%s ANG:%s_", name, s_entry);
    }
    else
    {
        (void)snprintf(l0, sizeof(l0), "%s ANG:%03lu.%lu", name,
                       (unsigned long)(a10 / 10U), (unsigned long)(a10 % 10U));
    }
    Pad(l0);
    if (Modes_Alarm())
    {
        l0[LCD_COLS - 1U] = '!';
    }

    Modes_FormatTemp(t, sizeof(t));
    if (Modes_HaveDist())
    {
        uint32_t mm = Modes_DistMm();
        if (Modes_IsSim())
        {
            (void)snprintf(l1, sizeof(l1), "D:%3lu.%lucm SIM",
                           (unsigned long)(mm / 10U), (unsigned long)(mm % 10U));
        }
        else
        {
            (void)snprintf(l1, sizeof(l1), "D:%3lu.%lucm T:%s",
                           (unsigned long)(mm / 10U), (unsigned long)(mm % 10U), t);
        }
    }
    else
    {
        (void)snprintf(l1, sizeof(l1), "D:---.-cm T:%s", t);
    }
    Pad(l1);

    (void)Lcd_Print(0U, l0);
    (void)Lcd_Print(1U, l1);
}

void Ui_Init(void)
{
    ClearEntry();
    s_lastLcd = 0U;
}

void Ui_Service(uint32_t nowMs)
{
    if (Modes_Get() != MODE_MANUAL)
    {
        ClearEntry();
    }
    if (Keypad_Service(nowMs))
    {
        HandleKey(Keypad_LastKey());
    }
    if (Time_Due(nowMs, &s_lastLcd, APP_LCD_PERIOD_MS))
    {
        Render();
    }
}
