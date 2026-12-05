# Mapa de pines - SonarStep (FRDM-MCXA156)

Fuente de los pines de J8, J3 y de las dos etapas de alimentacion: manual de la placa UM12121, tabla 16 y figura 16.
Todos los pines de usuario estan en J8 (FlexIO LCD, 2x14 hembra), salvo la alimentacion.

## Conector J8
| Funcion | Senal en el codigo | Pin MCU | Pin de J8 |
|---|---|---|---|
| HC-SR04 ECHO (captura CTIMER1, CT_INP8, ALT4) | APP_ECHO_PIN | P1_8 | 4 |
| HC-SR04 TRIG (GPIO) | APP_TRIG_PIN | P3_22 | 6 |
| Teclado fila 0 | APP_KEY_ROW0_PIN | P2_0 | 21 |
| Teclado fila 1 | APP_KEY_ROW1_PIN | P2_1 | 22 |
| Teclado fila 2 | APP_KEY_ROW2_PIN | P2_15 | 5 |
| Teclado fila 3 | APP_KEY_ROW3_PIN | P2_17 | 8 |
| Teclado columna 0 | APP_KEY_COL0_PIN | P2_19 | 9 |
| Teclado columna 1 | APP_KEY_COL1_PIN | P2_20 | 11 |
| Teclado columna 2 | APP_KEY_COL2_PIN | P2_21 | 12 |
| Teclado columna 3 | APP_KEY_COL3_PIN | P2_23 | 10 |
| Motor IN1 | APP_MOTOR_PIN_IN1 | P0_18 | 15 |
| Motor IN2 | APP_MOTOR_PIN_IN2 | P0_19 | 16 |
| Motor IN3 | APP_MOTOR_PIN_IN3 | P0_20 | 17 |
| Motor IN4 | APP_MOTOR_PIN_IN4 | P0_21 | 18 |
| LCD RS | APP_LCD_PIN_RS | P4_2 | 23 |
| LCD E | APP_LCD_PIN_E | P4_3 | 24 |
| LCD D4 | APP_LCD_PIN_D4 | P4_4 | 25 |
| LCD D5 | APP_LCD_PIN_D5 | P4_5 | 26 |
| LCD D6 | APP_LCD_PIN_D6 | P4_6 | 27 |
| LCD D7 | APP_LCD_PIN_D7 | P4_7 | 28 |
| 3.3 V (VDD_BOARD) | - | - | 1 |
| GND | - | - | 2 |

## Otros pines
| Funcion | Pin MCU | Donde |
|---|---|---|
| Consola UART (LPUART0) | P0_2 RX, P0_3 TX | MCU-Link, puerto virtual |
| SW2 (paro de emergencia) | P1_7 | boton SW2 de la placa |
| Sensor P3T1755 (I2C, LPI2C0, 0x48) | P0_16 SDA, P0_17 SCL | en la placa |
| Potenciometro (ADC1 canal 8) | P1_10 | Arduino J4 pin 2 (A0) |
| DAC | DAC0 | Arduino J2 |
| 5 V para HC-SR04 y LCD | SYS_5V0 | Arduino J3 pin 10 |

## Divisor del ECHO (HC-SR04 saca 5 V, el MCU admite 3.3 V)
ECHO --[1 kOhm]--+-- P1_8 (J8 pin 4)
                 |
               [2 kOhm]
                 |
                GND
En el pin llegan unos 3.3 V.

## Estado
- El motor 28BYJ-48 esta documentado en el codigo pero no esta conectado: el driver ULN2003 se quemo.
- Pendiente de comprobar en la placa: que el pin 1 de J8 coincida con la marca de la serigrafia.
