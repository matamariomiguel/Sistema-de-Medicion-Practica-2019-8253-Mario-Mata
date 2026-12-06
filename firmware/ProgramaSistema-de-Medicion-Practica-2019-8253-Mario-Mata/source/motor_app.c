#include <stdint.h>
#include <stdbool.h>

#include "fsl_device_registers.h"
#include "fsl_clock.h"
#include "fsl_reset.h"
#include "fsl_gpio.h"
#include "fsl_ctimer.h"

#include "motor_app.h"
#ifndef MOTOR_STEPS_PER_REV
#define MOTOR_STEPS_PER_REV   2048U
#endif

#define MOTOR_PINS       4U
#define MOTOR_TIMER      CTIMER2
#define MOTOR_STEP_US    3000U          /* un paso cada 3 ms */
#define MOTOR_MAX_DEG    180U

typedef struct
{
    GPIO_Type *gpio;
    PORT_Type *port;
    uint32_t   pin;
} motor_pin_t;

/* IN1..IN4: P2_1 (J8 pin 22), P4_3 (24), P4_5 (26), P4_7 (28) */
static const motor_pin_t s_pins[MOTOR_PINS] =
{
    { GPIO2, PORT2, 1U },
    { GPIO4, PORT4, 3U },
    { GPIO4, PORT4, 5U },
    { GPIO4, PORT4, 7U }
};

/* paso completo, dos bobinas a la vez */
static const uint8_t s_seq[4] = { 0x3U, 0x6U, 0xCU, 0x9U };

static volatile int32_t  s_pos = 0;
static volatile int32_t  s_target = 0;
static volatile bool     s_moving = false;
static volatile bool     s_arrived = false;
static volatile uint32_t s_count = 0U;
static volatile uint32_t s_idx = 0U;

static void Motor_Write(uint8_t bits)
{
    uint32_t i;

    for (i = 0U; i < MOTOR_PINS; i++)
    {
        GPIO_PinWrite(s_pins[i].gpio, s_pins[i].pin, (uint32_t)((bits >> i) & 0x01U));
    }
}

/* Interrupcion de CTIMER2: un paso por periodo mientras falte llegar al destino */
void CTIMER2_IRQHandler(void)
{
    if ((MOTOR_TIMER->IR & 1U) != 0U)
    {
        int32_t pos = s_pos;
        int32_t tgt = s_target;

        MOTOR_TIMER->IR = 1U;

        if (pos == tgt)
        {
            /* un periodo despues del ultimo paso: bobinas apagadas */
            MOTOR_TIMER->MCR = 2U;       /* sin interrupcion, solo reinicio del contador */
            Motor_Write(0U);
            s_moving = false;
            s_arrived = true;
        }
        else
        {
            if (tgt > pos)
            {
                s_idx = (s_idx + 1U) & 3U;
                pos++;
            }
            else
            {
                s_idx = (s_idx + 3U) & 3U;
                pos--;
            }
            Motor_Write(s_seq[s_idx]);
            s_pos = pos;
            s_count++;
        }
    }
    SDK_ISR_EXIT_BARRIER;
}

void Motor_Init(void)
{
    uint32_t i;
    gpio_pin_config_t outCfg;
    ctimer_config_t cfg;

    CLOCK_EnableClock(kCLOCK_GatePORT2);
    CLOCK_EnableClock(kCLOCK_GateGPIO2);
    CLOCK_EnableClock(kCLOCK_GatePORT4);
    CLOCK_EnableClock(kCLOCK_GateGPIO4);
    RESET_ReleasePeripheralReset(kPORT2_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kGPIO2_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kPORT4_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kGPIO4_RST_SHIFT_RSTn);

    outCfg.pinDirection = kGPIO_DigitalOutput;
    outCfg.outputLogic = 0U;
    for (i = 0U; i < MOTOR_PINS; i++)
    {
        s_pins[i].port->PCR[s_pins[i].pin] = PORT_PCR_MUX(0U);
        GPIO_PinInit(s_pins[i].gpio, s_pins[i].pin, &outCfg);
    }

    /* CTIMER2 a 1 MHz; MR0 fija el periodo y reinicia el contador */
    CLOCK_SetClockDiv(kCLOCK_DivCTIMER2, 1U);
    CLOCK_AttachClk(kFRO_HF_to_CTIMER2);
    RESET_ReleasePeripheralReset(kCTIMER2_RST_SHIFT_RSTn);

    CTIMER_GetDefaultConfig(&cfg);
    cfg.prescale = (96000000U / 1000000U) - 1U;
    CTIMER_Init(MOTOR_TIMER, &cfg);

    MOTOR_TIMER->MR[0] = MOTOR_STEP_US - 1U;
    MOTOR_TIMER->MCR = 2U;               /* reinicio en match, interrupcion apagada */
    MOTOR_TIMER->IR = 1U;
    NVIC_ClearPendingIRQ(CTIMER2_IRQn);
    EnableIRQ(CTIMER2_IRQn);
    CTIMER_StartTimer(MOTOR_TIMER);

    s_pos = 0;
    s_target = 0;
    s_idx = 0U;
    s_count = 0U;
    s_moving = false;
    s_arrived = false;
    Motor_Write(0U);
}

bool Motor_GoToDeg(uint32_t deg)
{
    int32_t tgt;

    if (deg > MOTOR_MAX_DEG)
    {
        return false;
    }

    tgt = (int32_t)(((deg * MOTOR_STEPS_PER_REV) + 180U) / 360U);

    if (tgt == s_pos)
    {
        s_arrived = true;
        return true;
    }

    s_arrived = false;
    s_target = tgt;
    s_moving = true;
    MOTOR_TIMER->IR = 1U;
    MOTOR_TIMER->MCR = 3U;               /* interrupcion + reinicio */
    return true;
}

void Motor_StopNow(void)
{
    MOTOR_TIMER->MCR = 2U;
    s_target = s_pos;
    s_moving = false;
    s_arrived = false;
    Motor_Write(0U);                     /* bobinas apagadas */
}

bool Motor_IsMoving(void)
{
    return s_moving;
}

bool Motor_TakeArrived(void)
{
    if (s_arrived)
    {
        s_arrived = false;
        return true;
    }
    return false;
}

uint32_t Motor_AngleDeg10(void)
{
    int32_t p = s_pos;

    if (p < 0)
    {
        p = 0;
    }
    return ((uint32_t)p * 3600U) / MOTOR_STEPS_PER_REV;
}

int32_t Motor_PositionSteps(void)
{
    return s_pos;
}

uint32_t Motor_StepCount(void)
{
    return s_count;
}
