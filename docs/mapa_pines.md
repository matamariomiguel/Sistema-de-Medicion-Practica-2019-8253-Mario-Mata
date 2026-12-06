# Mapa de pines - SonarStep (FRDM-MCXA156)

Fuente de los pines de J8, J3 y de las etapas de alimentación: manual de la placa UM12121, tabla 16 y figura 16.
Tabla completa exportada de ConfigTools: `docs/pines/pin_mux_MCXA156.csv`.

## HC-SR04, potenciómetro, DAC y RGB
| Función | Señal en el código | Pin MCU | Conector |
|---|---|---|---|
| HC-SR04 TRIG (GPIO) | APP_TRIG_PIN | P3_31 | J1 pin 10 (D4) |
| HC-SR04 ECHO (captura CTIMER1, CT_INP17, ALT4) | APP_ECHO_PIN | P3_1 | J1 pin 6 (D2) |
| Potenciómetro (ADC1 canal 8) | - | P1_10 | Arduino J4 pin 2 (A0) |
| DAC (tono de alarma) | - | DAC0 | Arduino J2 |
| LED RGB (activo en bajo) | - | P3_12 R, P3_13 G, P3_0 B | en la placa |
| SW2 (paro de emergencia) | - | P1_7 | botón SW2 de la placa |

## LCD HD44780 16x2, 4 bits por GPIO (conector J8)
| Función | Pin MCU | Pin de J8 |
|---|---|---|
| RS | P4_2 | 23 |
| E | P4_3 | 24 |
| D4 | P4_4 | 25 |
| D5 | P4_5 | 26 |
| D6 | P4_6 | 27 |
| D7 | P4_7 | 28 |
| RW | a GND | - |

VDD a 5 V, VSS a GND, V0 al potenciómetro de contraste, A (luz) a 5 V con resistencia, K a GND. D0 a D3 sin conectar.

## Teclado 4x4 (conector J8)
| Función | Señal en el código | Pin MCU | Pin de J8 |
|---|---|---|---|
| Fila 0 | APP_KEY_ROW0_PIN | P2_0 | 21 |
| Fila 1 | APP_KEY_ROW1_PIN | P2_1 | 22 |
| Fila 2 | APP_KEY_ROW2_PIN | P2_15 | 5 |
| Fila 3 | APP_KEY_ROW3_PIN | P2_17 | 8 |
| Columna 0 | APP_KEY_COL0_PIN | P2_19 | 9 |
| Columna 1 | APP_KEY_COL1_PIN | P2_20 | 11 |
| Columna 2 | APP_KEY_COL2_PIN | P2_21 | 12 |
| Columna 3 | APP_KEY_COL3_PIN | P2_23 | 10 |

## Motor 28BYJ-48 con ULN2003 (conector J8)
| Función | Señal en el código | Pin MCU | Pin de J8 |
|---|---|---|---|
| IN1 | APP_MOTOR_PIN_IN1 | P0_18 | 15 |
| IN2 | APP_MOTOR_PIN_IN2 | P0_19 | 16 |
| IN3 | APP_MOTOR_PIN_IN3 | P0_20 | 17 |
| IN4 | APP_MOTOR_PIN_IN4 | P0_21 | 18 |

## Comunicación
| Función | Pin MCU | Dónde |
|---|---|---|
| Consola UART (LPUART0, 115200 8N1) | P0_2 RX, P0_3 TX | MCU-Link, puerto virtual |
| Sensor P3T1755 (I2C, LPI2C0, 0x48) | P0_16 SDA, P0_17 SCL | en la placa |

## Alimentación
- 3.3 V (VDD_BOARD): J8 pin 1. GND: J8 pin 2.
- 5 V (SYS_5V0): Arduino J3 pin 10, para el HC-SR04 y el LCD.

## Divisor del ECHO (el HC-SR04 saca 5 V, el MCU admite 3.3 V)
```
ECHO --[1 kΩ]--+-- P3_1 (J1 pin 6)
               |
             [2 kΩ]
               |
              GND
```
En el pin llegan unos 3.3 V.

## Estado
- El HC-SR04 disponible está dañado (ECHO fijo en alto). La captura se validó con un puente TRIG-ECHO (J1 pin 10 a J1 pin 6).
- El motor 28BYJ-48 original se quemó y se reemplazó.
