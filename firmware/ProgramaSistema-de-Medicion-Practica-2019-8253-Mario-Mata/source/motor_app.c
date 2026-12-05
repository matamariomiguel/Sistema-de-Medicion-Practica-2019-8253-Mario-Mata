#include <stdint.h>

#include "fsl_device_registers.h"
#include "fsl_clock.h"
#include "fsl_reset.h"
#include "fsl_gpio.h"

#include "app_time.h"
#include "motor_app.h"

#define MOTOR_PINS       4U
#define MOTOR_STEP_MS    150U    /* LEDs: se ve el paso. Con motor real usa 3U */
#define MOTOR_SEQ_LEN    8U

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

/* medio paso */
static const uint8_t s_seq[MOTOR_SEQ_LEN] = { 0x1U, 0x3U, 0x2U, 0x6U, 0x4U, 0xCU, 0x8U, 0x9U };

static volatile int32_t s_dir = 0;
static uint32_t s_idx = 0U;
static uint32_t s_lastMs = 0U;
static uint32_t s_steps = 0U;

static void Motor_Write(uint8_t bits)
{
    uint32_t i;
    for (i = 0U; i < MOTOR_PINS; i++)
    {
        GPIO_PinWrite(s_pins[i].gpio, s_pins[i].pin, (uint32_t)((bits >> i) & 0x01U));
    }
}

void Motor_Init(void)
{
    uint32_t i;
    gpio_pin_config_t outCfg;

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
    s_dir = 0;
    s_idx = 0U;
    s_steps = 0U;
}

void Motor_Start(int32_t dir)
{
    s_dir = (dir >= 0) ? 1 : -1;
}

void Motor_Stop(void)
{
    s_dir = 0;
    Motor_Write(0U);      /* bobinas apagadas */
}

void Motor_Service(uint32_t nowMs)
{
    int32_t dir = s_dir;

    if (dir == 0)
    {
        return;
    }
    if (!Time_Due(nowMs, &s_lastMs, MOTOR_STEP_MS))
    {
        return;
    }

    if (dir > 0)
    {
        s_idx = (s_idx + 1U) % MOTOR_SEQ_LEN;
    }
    else
    {
        s_idx = (s_idx + MOTOR_SEQ_LEN - 1U) % MOTOR_SEQ_LEN;
    }
    Motor_Write(s_seq[s_idx]);
    s_steps++;
}

int32_t Motor_State(void)
{
    return s_dir;
}

uint32_t Motor_Steps(void)
{
    return s_steps;
}
