#include <stdio.h>
#include <string.h>

#include "app_modes.h"
#include "app_config.h"
#include "app_params.h"
#include "app_time.h"
#include "uart_app.h"
#include "sonar_app.h"
#include "motor_app.h"
#include "temp_app.h"
#include "adc_app.h"
#include "dac_app.h"
#include "ir_app.h"
#include "rgb_app.h"

typedef enum
{
    SC_IDLE = 0,
    SC_MOVE,
    SC_SETTLE,
    SC_MEAS
} scan_state_t;

/* ---- Estado general ---- */
static app_mode_t s_mode = MODE_WELCOME;
static uint32_t   s_now = 0U;
static uint32_t   s_modeStart = 0U;
static bool       s_started = false;

/* ---- Ultima medida ---- */
static bool       s_have = false;
static uint32_t   s_mm = 0U;
static uint32_t   s_seq = 0U;
static uint32_t   s_lastFails = 0U;
static uint32_t   s_noEcho = 0U;

/* ---- Barrido ---- */
static scan_state_t s_scan = SC_IDLE;
static uint32_t     s_scanAng = 0U;
static uint32_t     s_scanT0 = 0U;
static uint32_t     s_scanStateT = 0U;

/* ---- Alarma y falla ---- */
static uint32_t   s_lastCsv = 0U;
static uint32_t   s_lastSim = 0U;
static bool       s_alarm = false;
static char       s_reason[16] = "-";
static uint32_t   s_blinkLast = 0U;
static bool       s_blinkOn = false;

static void EnterMode(app_mode_t m);
static void ScanNext(void);

/* ======================= utilidades ======================= */
const char *Modes_Name(void)
{
    switch (s_mode)
    {
        case MODE_MANUAL: return "MAN";
        case MODE_SCAN:   return "SCAN";
        case MODE_ALARM:  return "ALARM";
        case MODE_FAULT:  return "FALLA";
        default:          return "INIT";
    }
}

void Modes_FormatTemp(char *buf, size_t n)
{
    int32_t c = Temp_GetCentiC();
    uint32_t a = (c < 0) ? (uint32_t)(-c) : (uint32_t)c;

    (void)snprintf(buf, n, "%s%lu.%lu", (c < 0) ? "-" : "",
                   (unsigned long)(a / 100U), (unsigned long)((a % 100U) / 10U));
}

void Modes_EmitCsv(bool withDist)
{
    uint32_t a10 = Motor_AngleDeg10();
    char t[16];

    Modes_FormatTemp(t, sizeof(t));
    if (withDist && s_have)
    {
        Uart_Printf("D,%lu,%lu.%lu,%lu.%lu,%s\r\n",
                    (unsigned long)s_now,
                    (unsigned long)(a10 / 10U), (unsigned long)(a10 % 10U),
                    (unsigned long)(s_mm / 10U), (unsigned long)(s_mm % 10U), t);
    }
    else
    {
        Uart_Printf("D,%lu,%lu.%lu,---,%s\r\n",
                    (unsigned long)s_now,
                    (unsigned long)(a10 / 10U), (unsigned long)(a10 % 10U), t);
    }
}

static void UpdateDac(void)
{
    Dac_SetDistanceCm(s_have ? ((s_mm + 5U) / 10U) : 0U);
}

/* ======================= barrido ======================= */
static void ScanMoveTo(uint32_t deg)
{
    (void)Motor_TakeArrived();
    (void)Motor_GoToDeg(deg);
    s_scanAng = deg;
    s_scan = SC_MOVE;
    s_scanStateT = s_now;
}

static void ScanStart(void)
{
    s_scanT0 = s_now;
    Uart_Printf("SCAN: inicio\r\n");
    ScanMoveTo(0U);
}

static void ScanFinish(void)
{
    Uart_Printf("SCAN: fin t=%lu ms\r\n", (unsigned long)Time_Elapsed(s_now, s_scanT0));
    s_scan = SC_IDLE;
    (void)Motor_TakeArrived();
    (void)Motor_GoToDeg(0U);
    EnterMode(MODE_MANUAL);
}

static void ScanNext(void)
{
    uint32_t n;

    if (s_scanAng >= 180U)
    {
        ScanFinish();
        return;
    }
    n = s_scanAng + APP_SCAN_STEP_DEG;
    if (n > 180U)
    {
        n = 180U;
    }
    ScanMoveTo(n);
}

static void ScanService(void)
{
    if ((s_scan == SC_SETTLE) && (Time_Elapsed(s_now, s_scanStateT) >= APP_SCAN_SETTLE_MS))
    {
        s_scan = SC_MEAS;
        s_scanStateT = s_now;
    }
    else if ((s_scan == SC_MEAS) && (Time_Elapsed(s_now, s_scanStateT) >= APP_SCAN_MEAS_TIMEOUT_MS))
    {
        s_have = false;
        s_seq++;
        Modes_EmitCsv(true);
        ScanNext();
    }
    else
    {
        /* esperando */
    }
}

/* ======================= modos ======================= */
static void LeaveMode(void)
{
    if ((s_mode == MODE_SCAN) && (s_scan != SC_IDLE))
    {
        s_scan = SC_IDLE;
        Motor_StopNow();
    }
}

static void EnterMode(app_mode_t m)
{
    s_mode = m;
    s_modeStart = s_now;
    s_noEcho = 0U;
    s_alarm = false;
    Dac_ToneStop();

    if (m == MODE_WELCOME)
    {
        Rgb_Set(false, false, true);
    }
    else
    {
        Rgb_Set(false, true, false);
    }
    UpdateDac();

    if (m == MODE_SCAN)
    {
        ScanStart();
    }
    if (m != MODE_WELCOME)
    {
        Uart_Printf("MODO: %s\r\n", Modes_Name());
    }
}

void Modes_Init(void)
{
    s_mode = MODE_WELCOME;
    s_started = false;
    s_have = false;
    s_scan = SC_IDLE;
    s_alarm = false;
    Rgb_Set(false, false, true);
}

app_mode_t Modes_Get(void)
{
    return s_mode;
}

bool Modes_Set(app_mode_t m)
{
    if ((s_mode == MODE_FAULT) || (s_mode == MODE_WELCOME))
    {
        return false;
    }
    if ((m != MODE_MANUAL) && (m != MODE_SCAN) && (m != MODE_ALARM))
    {
        return false;
    }
    if (m == s_mode)
    {
        return true;
    }
    LeaveMode();
    EnterMode(m);
    return true;
}

int Modes_GoTo(uint32_t deg)
{
    if (s_mode != MODE_MANUAL)
    {
        return 3;
    }
    if (deg > 180U)
    {
        return 2;
    }
    return Motor_GoToDeg(deg) ? 0 : 2;
}

void Modes_Fault(const char *reason)
{
    if (s_mode == MODE_FAULT)
    {
        return;
    }
    Motor_StopNow();
    Dac_ToneStop();
    s_scan = SC_IDLE;
    s_alarm = false;
    s_mode = MODE_FAULT;
    s_modeStart = s_now;

    (void)strncpy(s_reason, reason, sizeof(s_reason) - 1U);
    s_reason[sizeof(s_reason) - 1U] = '\0';

    s_blinkOn = true;
    s_blinkLast = s_now;
    Rgb_Set(true, false, false);
    Dac_SetDistanceCm(0U);
    Uart_Printf("FALLA: %s (envia RESET o presiona * para salir)\r\n", s_reason);
}

void Modes_Reset(void)
{
    LeaveMode();
    (void)strcpy(s_reason, "-");
    EnterMode(MODE_MANUAL);
}

const char *Modes_FaultReason(void)
{
    return s_reason;
}

bool Modes_IsSim(void)
{
    return (APP_SIM_DIST_FROM_POT != 0U);
}

bool Modes_HaveDist(void)
{
    return s_have;
}

uint32_t Modes_DistMm(void)
{
    return s_mm;
}

uint32_t Modes_MeasSeq(void)
{
    return s_seq;
}

bool Modes_Alarm(void)
{
    return s_alarm;
}

uint32_t Modes_NoEchoCount(void)
{
    return s_noEcho;
}

/* ======================= servicio ======================= */
static void CheckNoEcho(void)
{
    if (s_noEcho < APP_FAIL_NOECHO_COUNT)
    {
        return;
    }
    if ((s_mode == MODE_ALARM) ||
        ((s_mode == MODE_MANUAL) && (APP_FAIL_NOECHO_ALARM_ONLY == 0U)))
    {
        Modes_Fault("SIN ECO");
    }
}

static void OnEvent(void)
{
    UpdateDac();
    if (s_mode == MODE_SCAN)
    {
        if (s_scan == SC_MEAS)
        {
            Modes_EmitCsv(true);
            ScanNext();
        }
    }
    else if ((s_mode == MODE_MANUAL) || (s_mode == MODE_ALARM))
    {
        if ((APP_TELEMETRY_PERIOD_MS == 0U) ||
            (Time_Elapsed(s_now, s_lastCsv) >= APP_TELEMETRY_PERIOD_MS))
        {
            s_lastCsv = s_now;
            Modes_EmitCsv(true);
        }
    }
    else
    {
        /* BIENVENIDA y FALLA no publican telemetria */
    }
}

static void OnArrived(void)
{
    if (s_mode == MODE_SCAN)
    {
        if (s_scan == SC_MOVE)
        {
            s_scan = SC_SETTLE;
            s_scanStateT = s_now;
        }
    }
    else if (s_mode == MODE_MANUAL)
    {
        uint32_t a10 = Motor_AngleDeg10();
        Uart_Printf("MOTOR: llego a %lu.%lu grados\r\n",
                    (unsigned long)(a10 / 10U), (unsigned long)(a10 % 10U));
    }
    else
    {
        /* sin accion */
    }
}

static void AlarmService(void)
{
    uint32_t thr = Adc_ThresholdCm();
    bool a = false;

    if (s_have && (s_mm < (thr * 10U)))
    {
        a = true;
    }
    if ((APP_IR_TRIGGERS_ALARM != 0U) && Ir_Detected())
    {
        a = true;
    }

    if (a && !s_alarm)
    {
        s_alarm = true;
        Dac_ToneStart();
        Rgb_Set(true, false, false);
        Uart_Printf("ALARMA: ON  umbral=%lu cm\r\n", (unsigned long)thr);
    }
    else if (!a && s_alarm)
    {
        s_alarm = false;
        Dac_ToneStop();
        Rgb_Set(false, true, false);
        Uart_Printf("ALARMA: OFF\r\n");
    }
    else
    {
        /* sin cambio */
    }
}

static void FaultService(void)
{
    if (Time_Elapsed(s_now, s_blinkLast) >= APP_FAULT_BLINK_MS)
    {
        s_blinkLast = s_now;
        s_blinkOn = !s_blinkOn;
        Rgb_Set(s_blinkOn, false, false);
    }
}

void Modes_Service(uint32_t nowMs)
{
    uint32_t mm;
    uint32_t f;

    s_now = nowMs;
    if (!s_started)
    {
        s_started = true;
        s_modeStart = nowMs;
        s_lastFails = Sonar_TimeoutCount() + Sonar_RangeErrorCount();
    }

    if (APP_SIM_DIST_FROM_POT != 0U)
    {
        /* PRUEBA: distancia simulada con el potenciometro */
        if (Time_Due(nowMs, &s_lastSim, APP_SIM_PERIOD_MS))
        {
            s_mm = Adc_ThresholdCm() * 10U;
            s_have = true;
            s_noEcho = 0U;
            s_seq++;
            OnEvent();
        }
    }
    else
    {
        /* intentos sin eco o fuera de rango */
        f = Sonar_TimeoutCount() + Sonar_RangeErrorCount();
        if (f != s_lastFails)
        {
            uint32_t n = f - s_lastFails;
            s_lastFails = f;
            s_have = false;
            s_noEcho += n;
            s_seq++;
            OnEvent();
            CheckNoEcho();
        }

        /* medida valida */
        if (Sonar_Take(&mm))
        {
            s_mm = mm;
            s_have = true;
            s_noEcho = 0U;
            s_seq++;
            OnEvent();
        }
    }

    if (Motor_TakeArrived())
    {
        OnArrived();
    }

    switch (s_mode)
    {
        case MODE_WELCOME:
            if (Time_Elapsed(nowMs, s_modeStart) >= APP_WELCOME_MS)
            {
                EnterMode(MODE_MANUAL);
            }
            break;
        case MODE_SCAN:
            ScanService();
            break;
        case MODE_ALARM:
            AlarmService();
            break;
        case MODE_FAULT:
            FaultService();
            break;
        default:
            break;
    }
}
