#include <stdint.h>
#include <stdbool.h>

#include "fsl_device_registers.h"
#include "fsl_clock.h"
#include "fsl_reset.h"
#include "fsl_gpio.h"

#include "app_time.h"
#include "lcd_app.h"

/* ---- Pines del LCD (todos en el puerto 4) ---- */
#define LCD_GPIO        GPIO4
#define LCD_PORT        PORT4
#define LCD_PIN_RS      2U
#define LCD_PIN_E       3U
#define LCD_PIN_D4      4U
#define LCD_PIN_D5      5U
#define LCD_PIN_D6      6U
#define LCD_PIN_D7      7U

#define LCD_Q_SIZE      128U
#define LCD_Q_MASK      (LCD_Q_SIZE - 1U)
#define LCD_COLS        16U

enum { K_NIB = 0, K_CMD = 1, K_DATA = 2 };

static uint8_t  s_kind[LCD_Q_SIZE];
static uint8_t  s_val[LCD_Q_SIZE];
static uint8_t  s_wait[LCD_Q_SIZE];
static uint32_t s_head = 0U;
static uint32_t s_tail = 0U;
static uint32_t s_count = 0U;

static uint32_t s_lastMs = 0U;
static uint32_t s_curWait = 30U;

/* Espera de ~1 us para el ancho del pulso E (el HD44780 pide >= 450 ns).
   Es un lazo de unos cientos de ciclos, muy por debajo de 1 ms. */
static void Lcd_ShortDelay(void)
{
    volatile uint32_t i;

    for (i = 0U; i < 40U; i++)
    {
        __NOP();
    }
}

static void Lcd_Pin(uint32_t pin, uint32_t level)
{
    GPIO_PinWrite(LCD_GPIO, pin, (uint8_t)level);
}

/* Pone un nibble en D4..D7 y da el pulso en E */
static void Lcd_WriteNibble(uint8_t nib)
{
    Lcd_Pin(LCD_PIN_D4, (uint32_t)((nib >> 0U) & 1U));
    Lcd_Pin(LCD_PIN_D5, (uint32_t)((nib >> 1U) & 1U));
    Lcd_Pin(LCD_PIN_D6, (uint32_t)((nib >> 2U) & 1U));
    Lcd_Pin(LCD_PIN_D7, (uint32_t)((nib >> 3U) & 1U));
    Lcd_ShortDelay();
    Lcd_Pin(LCD_PIN_E, 1U);
    Lcd_ShortDelay();
    Lcd_Pin(LCD_PIN_E, 0U);
    Lcd_ShortDelay();
}

static bool Lcd_Push(uint8_t kind, uint8_t val, uint8_t waitMs)
{
    if (s_count >= LCD_Q_SIZE)
    {
        return false;
    }
    s_kind[s_tail] = kind;
    s_val[s_tail] = val;
    s_wait[s_tail] = waitMs;
    s_tail = (s_tail + 1U) & LCD_Q_MASK;
    s_count++;
    return true;
}

static void Lcd_InitPin(uint32_t pin)
{
    gpio_pin_config_t cfg;

    LCD_PORT->PCR[pin] = PORT_PCR_MUX(0U);
    cfg.pinDirection = kGPIO_DigitalOutput;
    cfg.outputLogic = 0U;
    GPIO_PinInit(LCD_GPIO, pin, &cfg);
}

void Lcd_Init(void)
{
    s_head = 0U;
    s_tail = 0U;
    s_count = 0U;
    s_lastMs = 0U;
    s_curWait = 30U;     /* espera inicial tras encender */

    CLOCK_EnableClock(kCLOCK_GatePORT4);
    CLOCK_EnableClock(kCLOCK_GateGPIO4);
    RESET_ReleasePeripheralReset(kPORT4_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kGPIO4_RST_SHIFT_RSTn);

    Lcd_InitPin(LCD_PIN_RS);
    Lcd_InitPin(LCD_PIN_E);
    Lcd_InitPin(LCD_PIN_D4);
    Lcd_InitPin(LCD_PIN_D5);
    Lcd_InitPin(LCD_PIN_D6);
    Lcd_InitPin(LCD_PIN_D7);

    /* secuencia de inicio HD44780 en modo de 4 bits (sin bloquear) */
    (void)Lcd_Push(K_NIB, 0x03U, 5U);
    (void)Lcd_Push(K_NIB, 0x03U, 1U);
    (void)Lcd_Push(K_NIB, 0x03U, 1U);
    (void)Lcd_Push(K_NIB, 0x02U, 1U);
    (void)Lcd_Push(K_CMD, 0x28U, 1U);   /* 4 bits, 2 lineas, 5x8 */
    (void)Lcd_Push(K_CMD, 0x08U, 1U);   /* display apagado */
    (void)Lcd_Push(K_CMD, 0x01U, 3U);   /* borrar */
    (void)Lcd_Push(K_CMD, 0x06U, 1U);   /* incremento */
    (void)Lcd_Push(K_CMD, 0x0CU, 1U);   /* display encendido, sin cursor */
}

void Lcd_Service(uint32_t nowMs)
{
    uint8_t kind;
    uint8_t val;

    if (s_count == 0U)
    {
        return;
    }
    if ((uint32_t)(nowMs - s_lastMs) < s_curWait)
    {
        return;
    }

    kind = s_kind[s_head];
    val = s_val[s_head];
    s_curWait = s_wait[s_head];
    s_head = (s_head + 1U) & LCD_Q_MASK;
    s_count--;

    if (kind == K_NIB)
    {
        Lcd_Pin(LCD_PIN_RS, 0U);
        Lcd_WriteNibble((uint8_t)(val & 0x0FU));
    }
    else
    {
        Lcd_Pin(LCD_PIN_RS, (kind == K_DATA) ? 1U : 0U);
        Lcd_WriteNibble((uint8_t)(val >> 4U));
        Lcd_WriteNibble((uint8_t)(val & 0x0FU));
    }
    s_lastMs = nowMs;
}

bool Lcd_Print(uint8_t row, const char *text)
{
    uint32_t i;
    bool end = false;

    if ((LCD_Q_SIZE - s_count) < (LCD_COLS + 1U))
    {
        return false;
    }

    (void)Lcd_Push(K_CMD, (uint8_t)(0x80U | ((row != 0U) ? 0x40U : 0x00U)), 1U);
    for (i = 0U; i < LCD_COLS; i++)
    {
        char c = ' ';
        if ((!end) && (text[i] != '\0'))
        {
            c = text[i];
        }
        else
        {
            end = true;
        }
        (void)Lcd_Push(K_DATA, (uint8_t)c, 1U);
    }
    return true;
}

uint32_t Lcd_ErrorCount(void)
{
    return 0U;
}
