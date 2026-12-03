# Mapa de pines

| Señal | Pin del MCU | Pin del header | Periférico | Dirección / nota |
|---|---|---|---|---|
| P3T1755 SDA | P0_16 | Arduino (LPI2C0) | I2C | Dirección 0x48 (7 bits) |
| P3T1755 SCL | P0_17 | Arduino (LPI2C0) | I2C | Sensor en placa (U5) |
| UART RX | P0_2 | MCU-Link (USB) | LPUART0 | 115200 8N1 |
| UART TX | P0_3 | MCU-Link (USB) | LPUART0 | 115200 8N1 |
| SW2 (paro de emergencia) | P1_7 | En placa | GPIO | Interrupción por flanco, activo en bajo |
| LED RGB D12, rojo | P3_12 | En placa | GPIO | Activo en bajo. Verde y azul: ver board.h |
| Potenciómetro (ADC) | P1_10 | J4 pin 2 (Arduino A0) | ADC1, canal 8 | Extremos a 3V3 y GND |
| HC-SR04 ECHO | [pendiente] | [pendiente] | CTIMER (captura) | Divisor 1 kΩ / 2 kΩ hacia 3,3 V |
| HC-SR04 TRIG | [pendiente] | [pendiente] | GPIO | Salida |
| Teclado, 4 filas | [pendiente] | [pendiente] | GPIO | Salidas |
| Teclado, 4 columnas | [pendiente] | [pendiente] | GPIO | Entradas con pull-up |
| LCD RS, E, D4 a D7 | [pendiente] | [pendiente] | GPIO | Salidas; RW a GND |
| Motor IN1 a IN4 (ULN2003) | [pendiente] | [pendiente] | GPIO | Salidas; fuente de 5 V externa |
| Salida del DAC | [pendiente] | [pendiente] | DAC | 0 a 3,0 V |
