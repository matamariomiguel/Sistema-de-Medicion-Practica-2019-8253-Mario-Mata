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

/* ===== HC-SR04 ===== */
/* TRIG: P3_22 = J8 pin 6 */
#define APP_TRIG_GPIO         GPIO3
#define APP_TRIG_PORT         PORT3
#define APP_TRIG_PIN          22U

/* ECHO: P1_8 = J8 pin 4 (CT_INP8, ALT4), por el divisor de 1k/2k */
#define APP_ECHO_GPIO         GPIO1
#define APP_ECHO_PORT         PORT1
#define APP_ECHO_PIN          8U
#define APP_ECHO_IRQn         GPIO1_IRQn
#define APP_ECHO_IRQHandler   GPIO1_IRQHandler
#define APP_ECHO_PORT_CLK     kCLOCK_GatePORT1
#define APP_ECHO_GPIO_CLK     kCLOCK_GateGPIO1
#define APP_ECHO_PORT_RST     kPORT1_RST_SHIFT_RSTn
#define APP_ECHO_GPIO_RST     kGPIO1_RST_SHIFT_RSTn


/* Modo de medicion del ECHO:
   0 = interrupcion de GPIO en ambos flancos + lectura del contador de CTIMER1 (funciona)
   1 = captura por hardware: CTIMER1 canal 0 con la entrada CT_INPn del pin ECHO (requisito TMR-01)
   Para el modo 1 hay que llenar los dos valores de abajo con lo que muestre
   ConfigTools > Pins para el pin ECHO (la funcion CT_INPn y su ALT). */
#define APP_ECHO_CAPTURE_HW   0U
#define APP_ECHO_ALT          0U    /* numero ALT del pin que da CT_INPn */
#define APP_ECHO_CT_INP       0U    /* numero n de CT_INPn */

/* ===== Sensor infrarrojo digital (FC-51): OUT activo en bajo ===== */
/* P1_14 = J1 pin 16 (D7). Solo se lee por polling, sin interrupcion. */
#define APP_IR_GPIO           GPIO1
#define APP_IR_PORT           PORT1
#define APP_IR_PIN            14U
#define APP_IR_PORT_CLK       kCLOCK_GatePORT1
#define APP_IR_GPIO_CLK       kCLOCK_GateGPIO1
#define APP_IR_PORT_RST       kPORT1_RST_SHIFT_RSTn
#define APP_IR_GPIO_RST       kGPIO1_RST_SHIFT_RSTn



#endif /* APP_CONFIG_H */
