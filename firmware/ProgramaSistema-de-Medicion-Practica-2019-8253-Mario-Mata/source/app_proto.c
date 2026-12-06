#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

#include "app_proto.h"
#include "app_params.h"
#include "app_time.h"
#include "app_modes.h"
#include "uart_app.h"
#include "temp_app.h"
#include "motor_app.h"
#include "adc_app.h"

#define LINE_MAX_CHARS  40U
#define RX_PER_CALL     64U

static char     s_line[LINE_MAX_CHARS];
static uint32_t s_len = 0U;
static bool     s_over = false;

static bool     s_measPend = false;
static uint32_t s_measSeq = 0U;
static uint32_t s_measT0 = 0U;
static uint32_t s_now = 0U;

static void Ok(void)       { Uart_Puts("OK\r\n"); }
static void Err(int code)  { Uart_Printf("ERR %d\r\n", code); }

static void FormatDist(char *buf, size_t n)
{
    if (Modes_HaveDist())
    {
        uint32_t mm = Modes_DistMm();
        (void)snprintf(buf, n, "%lu.%lu", (unsigned long)(mm / 10U), (unsigned long)(mm % 10U));
    }
    else
    {
        (void)snprintf(buf, n, "---");
    }
}

/* ---- comandos ---- */
static void CmdMode(const char *arg)
{
    app_mode_t m;
    app_mode_t cur = Modes_Get();

    if (arg == NULL)
    {
        Err(1);
        return;
    }
    if (strcmp(arg, "MAN") == 0)        { m = MODE_MANUAL; }
    else if (strcmp(arg, "SCAN") == 0)  { m = MODE_SCAN; }
    else if (strcmp(arg, "ALARM") == 0) { m = MODE_ALARM; }
    else
    {
        Err(1);
        return;
    }

    if ((cur == MODE_FAULT) || (cur == MODE_WELCOME))
    {
        Err(3);
        return;
    }
    if (Modes_Set(m))
    {
        Ok();
    }
    else
    {
        Err(3);
    }
}

static void CmdGoto(const char *arg)
{
    char *end = NULL;
    long v;
    int r;

    if (arg == NULL)
    {
        Err(1);
        return;
    }
    v = strtol(arg, &end, 10);
    if ((end == arg) || (*end != '\0'))
    {
        Err(1);
        return;
    }
    if ((v < 0L) || (v > 180L))
    {
        Err(2);
        return;
    }
    r = Modes_GoTo((uint32_t)v);
    if (r == 0)
    {
        Ok();
    }
    else
    {
        Err(r);
    }
}

static void CmdTemp(void)
{
    char t[16];

    Modes_FormatTemp(t, sizeof(t));
    Uart_Printf("OK TEMP=%s%s\r\n", t, Temp_IsValid() ? "" : " (20 C por defecto)");
}

static void CmdStatus(void)
{
    char d[16];
    char t[16];
    uint32_t a10 = Motor_AngleDeg10();

    FormatDist(d, sizeof(d));
    Modes_FormatTemp(t, sizeof(t));
    Uart_Printf("OK MODE=%s ANG=%lu.%lu DIST=%s TEMP=%s THR=%lu ALARM=%d FAULT=%s\r\n",
                Modes_Name(),
                (unsigned long)(a10 / 10U), (unsigned long)(a10 % 10U),
                d, t,
                (unsigned long)Adc_ThresholdCm(),
                (int)Modes_Alarm(),
                Modes_FaultReason());
}

static void Process(char *line)
{
    char *arg = NULL;
    char *sp;
    uint32_t n = (uint32_t)strlen(line);

    while ((n > 0U) && ((line[n - 1U] == ' ') || (line[n - 1U] == '\t')))
    {
        n--;
        line[n] = '\0';
    }
    sp = strchr(line, ' ');
    if (sp != NULL)
    {
        *sp = '\0';
        arg = sp + 1;
        while (*arg == ' ')
        {
            arg++;
        }
        if (*arg == '\0')
        {
            arg = NULL;
        }
    }

    if (strcmp(line, "MODE") == 0)         { CmdMode(arg); }
    else if (strcmp(line, "GOTO") == 0)    { CmdGoto(arg); }
    else if (strcmp(line, "MEAS") == 0)
    {
        if (arg != NULL)
        {
            Err(1);
        }
        else
        {
            s_measPend = true;
            s_measSeq = Modes_MeasSeq();
            s_measT0 = s_now;
        }
    }
    else if (strcmp(line, "TEMP") == 0)
    {
        if (arg != NULL) { Err(1); } else { CmdTemp(); }
    }
    else if (strcmp(line, "STATUS") == 0)
    {
        if (arg != NULL) { Err(1); } else { CmdStatus(); }
    }
    else if (strcmp(line, "STOP") == 0)
    {
        if (arg != NULL) { Err(1); } else { Modes_Fault("STOP"); Ok(); }
    }
    else if (strcmp(line, "RESET") == 0)
    {
        if (arg != NULL) { Err(1); } else { Modes_Reset(); Ok(); }
    }
    else
    {
        Err(1);
    }
}

void Proto_Init(void)
{
    s_len = 0U;
    s_over = false;
    s_measPend = false;
}

void Proto_Service(uint32_t nowMs)
{
    uint8_t b;
    uint32_t guard = 0U;

    s_now = nowMs;

    while ((guard < RX_PER_CALL) && Uart_ReadByte(&b))
    {
        char c = (char)b;
        guard++;

        if ((c == '\r') || (c == '\n'))
        {
            if (s_over)
            {
                Err(1);
            }
            else if (s_len > 0U)
            {
                s_line[s_len] = '\0';
                Process(s_line);
            }
            else
            {
                /* linea vacia */
            }
            s_len = 0U;
            s_over = false;
        }
        else if (s_len < (LINE_MAX_CHARS - 1U))
        {
            s_line[s_len] = (char)toupper((unsigned char)c);
            s_len++;
        }
        else
        {
            s_over = true;
        }
    }

    if (s_measPend)
    {
        if (Modes_MeasSeq() != s_measSeq)
        {
            s_measPend = false;
            Ok();
            Modes_EmitCsv(true);
        }
        else if (Time_Elapsed(nowMs, s_measT0) >= APP_MEAS_TIMEOUT_MS)
        {
            s_measPend = false;
            Ok();
            Modes_EmitCsv(false);
        }
        else
        {
            /* esperando la medida */
        }
    }
}
