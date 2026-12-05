#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "board.h"
#include "fsl_device_registers.h"

/* ===== UART de la consola (MCU-Link): P0_2 RX, P0_3 TX ===== */
#define APP_UART              LPUART0
#define APP_UART_IRQn         LPUART0_IRQn
#define APP_UART_IRQHandler   LPUART0_IRQHandler

/* ===== SW2: paro de emergencia, P1_7, activo en bajo, pull-up ===== */
#define APP_SW2_GPIO          GPIO1
#define APP_SW2_PORT          PORT1
#define APP_SW2_PIN           7U
#define APP_SW2_IRQn          GPIO1_IRQn
#define APP_SW2_IRQHandler    GPIO1_IRQHandler

/* ===== I2C: P3T1755 en placa, LPI2C0 (P0_16 SDA, P0_17 SCL), direccion 7 bits ===== */
#define APP_I2C_ADDR_TEMP     0x48U
#define APP_TEMP_FALLBACK_C   20

/* ===== ADC del potenciometro (umbral): P1_10 = ADC1, canal 8 ===== */
#define APP_ADC_BASE          ADC1
#define APP_ADC_CHANNEL       8U

/* ===== Base de tiempo ===== */
#define APP_TICK_TIMER        CTIMER0
#define APP_TICK_IRQn         CTIMER0_IRQn

/* ===== Parametros del enunciado ===== */
#define APP_ECHO_TIMEOUT_US   30000U
#define APP_KEY_DEBOUNCE_MS   20U
#define APP_SCAN_STEP_DEG     5U

/* ===== LCD HD44780, 4 bits, RW a GND: P4_2 a P4_7 (J8 pines 23 a 28) ===== */
#define APP_LCD_GPIO          GPIO4
#define APP_LCD_PORT          PORT4
#define APP_LCD_PIN_RS        2U
#define APP_LCD_PIN_E         3U
#define APP_LCD_PIN_D4        4U
#define APP_LCD_PIN_D5        5U
#define APP_LCD_PIN_D6        6U
#define APP_LCD_PIN_D7        7U

/* ===== Teclado 4x4, todo en GPIO2: filas salida, columnas entrada con pull-up ===== */
#define APP_KEY_GPIO          GPIO2
#define APP_KEY_PORT          PORT2
#define APP_KEY_ROW0_PIN      0U
#define APP_KEY_ROW1_PIN      1U
#define APP_KEY_ROW2_PIN      15U
#define APP_KEY_ROW3_PIN      17U
#define APP_KEY_COL0_PIN      19U
#define APP_KEY_COL1_PIN      20U
#define APP_KEY_COL2_PIN      21U
#define APP_KEY_COL3_PIN      23U

/* ===== Motor 28BYJ-48, IN1 a IN4 del driver: P0_18 a P0_21 ===== */
#define APP_MOTOR_GPIO        GPIO0
#define APP_MOTOR_PORT        PORT0
#define APP_MOTOR_PIN_IN1     18U
#define APP_MOTOR_PIN_IN2     19U
#define APP_MOTOR_PIN_IN3     20U
#define APP_MOTOR_PIN_IN4     21U

/* ===== HC-SR04 ===== */
/* TRIG: P3_22 (J8 pin 6). Si no puedes conectar J8, usa D4 = P3_31 (J1 pin 10) y pon 31U */
#define APP_TRIG_GPIO         GPIO3
#define APP_TRIG_PORT         PORT3
#define APP_TRIG_PIN          31U

/* ECHO: P2_5 (J4 pin 4, A1), por el divisor de 1k/2k */
#define APP_ECHO_GPIO         GPIO2
#define APP_ECHO_PORT         PORT2
#define APP_ECHO_PIN          5U
#define APP_ECHO_IRQn         GPIO2_IRQn
#define APP_ECHO_IRQHandler   GPIO2_IRQHandler
#define APP_ECHO_PORT_CLK     kCLOCK_GatePORT2
#define APP_ECHO_GPIO_CLK     kCLOCK_GateGPIO2
#define APP_ECHO_PORT_RST     kPORT2_RST_SHIFT_RSTn
#define APP_ECHO_GPIO_RST     kGPIO2_RST_SHIFT_RSTn

/* Modo de medicion del ECHO:
   0 = interrupcion de GPIO en ambos flancos y lectura del contador de CTIMER1 (funciona ya)
   1 = captura por hardware con CT_INPn (poner abajo el ALT y el nombre de INPUTMUX de P2_5) */
#define APP_ECHO_CAPTURE_HW   0U
#define APP_ECHO_MUX          0U
#define APP_ECHO_INPUTMUX_SIGNAL  kINPUTMUX_CtimerInp8ToTimer1Captsel

#endif
