# Mapa de pines - SonarStep (FRDM-MCXA156)

Fuente de los pines de J8, J3 y de las dos etapas de alimentacion: manual de la placa UM12121, tabla 16 y figura 16.
Tabla completa exportada de ConfigTools: `docs/pines/pin_mux_MCXA156.csv`.

## Sensores y actuadores
| Funcion | Senal en el codigo | Pin MCU | Conector |
|---|---|---|---|
| HC-SR04 TRIG (GPIO) | APP_TRIG_PIN | P3_31 | J1 pin 10 (D4) |
| HC-SR04 ECHO (captura CTIMER1, CT_INP17, ALT4) | APP_ECHO_PIN | P3_1 | J1 pin 6 (D2) |
| Sensor IR FC-51 (activo en bajo, alarma adicional) | - | P1_14 | J1 pin 16 (D7) |
| Potenciometro (ADC1 canal 8) | - | P1_10 | Arduino J4 pin 2 (A0) |
| DAC (tono de alarma) | - | DAC0 | Arduino J2 |
| LED RGB (activo en bajo) | - | P3_12 R, P3_13 G, P3_0 B | en la placa |
| SW2 (paro de emergencia) | - | P1_7 | boton SW2 de la placa |

## Teclado 4x4 (conector J8)
| Funcion | Senal en el codigo | Pin MCU | Pin de J8 |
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
| Funcion | Senal en el codigo | Pin MCU | Pin de J8 |
|---|---|---|---|
| IN1 | APP_MOTOR_PIN_IN1 | P0_18 | 15 |
| IN2 | APP_MOTOR_PIN_IN2 | P0_19 | 16 |
| IN3 | APP_MOTOR_PIN_IN3 | P0_20 | 17 |
| IN4 | APP_MOTOR_PIN_IN4 | P0_21 | 18 |

## Comunicacion
| Funcion | Pin MCU | Donde |
|---|---|---|
| Consola UART (LPUART0, 115200 8N1) | P0_2 RX, P0_3 TX | MCU-Link, puerto virtual |
| Sensor P3T1755 (I2C, LPI2C0, 0x48) | P0_16 SDA, P0_17 SCL | en la placa |
| LCD 16x2 con PCF8574 (I2C, 0x27) | VERIFICAR: bus y pines | modulo externo |

## Alimentacion
- 3.3 V (VDD_BOARD): J8 pin 1. GND: J8 pin 2.
- El HC-SR04 se alimenta a 3.3 V. Aun asi el ECHO pasa por un divisor de proteccion.

## Divisor del ECHO
ECHO --[1 kOhm]--+-- P3_1 (J1 pin 6)
                 |
               [2 kOhm]
                 |
                GND
En el pin llegan unos 3.3 V.

## Estado
- El HC-SR04 disponible esta danado (ECHO fijo en alto). La captura se valido con un puente TRIG-ECHO (J1 pin 10 a J1 pin 6).
- El LCD de la practica es I2C, no HD44780 por GPIO (GPIO-02): desviacion documentada.
