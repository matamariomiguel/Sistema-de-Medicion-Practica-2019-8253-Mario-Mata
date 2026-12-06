# Inconvenientes y limitaciones

Práctica 2L SonarStep, FRDM-MCXA156. Documento de lo que no se pudo completar, por qué, y qué se hizo para demostrar el resto.

## 1. Resumen

| Elemento | Estado | Motivo |
|---|---|---|
| M1 Exactitud 10/50/100/200 cm | No realizada | HC-SR04 dañado |
| M2 Repetibilidad | No realizada | HC-SR04 dañado |
| M3 Frecuencia ≥ 15 Hz con eco real | No verificada con eco real | HC-SR04 dañado |
| PA-3 Distancia real en LCD | No realizada | HC-SR04 dañado |
| PA-5 Alarma por distancia del sonar | No realizada con sonar | HC-SR04 dañado |
| GPIO-02 LCD HD44780 por GPIO | Desviación | El LCD del proyecto es I2C (PCF8574) |
| M4 Error angular | Cumple en la ronda 2 (1.0°) | Ronda 1 dio 4.0° (ver sección 4) |

Todo lo demás (PA-1, PA-2, PA-4, PA-6, PA-7, FALLA por 5 lecturas sin eco, TMR-01, M5, M6) se probó en hardware y tiene evidencia en `docs/evidencias/`.

## 2. Falla del sensor HC-SR04

**Síntoma.** El pin ECHO del sensor permanece en nivel alto en reposo, sin recibir disparo. Un HC-SR04 sano lo deja en 0 V. Por eso el firmware nunca ve un pulso de eco válido, vence el timeout de 30 ms y muestra `D:---.-cm` en el LCD y `---` por UART.

**Diagnóstico realizado.**
- Con el sensor alimentado a 5 V (VCC medido en 4.9 V) y el pin TRIG desconectado, el ECHO sigue en unos 3 V.
- El mismo comportamiento se observó con distintos cableados y alimentando el sensor a 3.3 V y a 5 V.
- Se descartó el firmware: la captura de hardware se validó con un puente TRIG→ECHO, sin sensor. Se generaron 500 µs y se midieron 500 µs, con la interrupción de captura funcionando (evidencia: `TMR-01_captura_hw.txt`).
- Se probó la captura en el pin de ECHO alternativo [completar si se hizo el autotest con P1_8].
- Conclusión: la causa más probable es un defecto del propio módulo (salida atascada). No se pudo conseguir otro sensor dentro del plazo.

**Consecuencia.** No se pudieron medir exactitud, repetibilidad ni frecuencia de medición con eco real. Estas pruebas son la parte de Desempeño que depende del sensor.

**Qué se hizo para cubrir el resto.**
- Captura de hardware (TMR-01) validada con el puente TRIG→ECHO.
- Comportamiento sin eco (PA-4) demostrado: `---` por UART, `D:---.-cm` en LCD, el sistema permanece en MANUAL.
- FALLA por 5 lecturas sin eco consecutivas demostrada en modo ALARMA.
- La alarma (tono por DAC y LED rojo) se probó con el sensor infrarrojo FC-51 como disparador adicional (PA-6) [confirmar resultado].
- El firmware conserva un modo de simulación de distancia desde el potenciómetro (`APP_SIM_DIST_FROM_POT`), desactivado en la entrega, que sirve para probar la lógica de alarma sin sensor.

**Cómo completarlo con un sensor sano.** Con el sensor conectado como indica `docs/mapa_pines.md` (VCC 5 V, TRIG a P3_31, ECHO por divisor 1k/2k a P3_1): M1 con 5 lecturas a cada distancia, M2 con 20 lecturas a 50 cm, M3 con los tiempos `t_ms` de la telemetría, y PA-3 y PA-5 con foto de LCD y log de UART.

## 3. Desviaciones del enunciado

- **GPIO-02, LCD.** El enunciado pide un driver propio HD44780 en 4 bits por GPIO. El LCD disponible es un módulo con backpack PCF8574 por I2C (dirección 0x27). Se escribió un driver propio para ese módulo, pero no cumple el modo de 4 bits por GPIO. Se consultará con el profesor si se acepta la desviación.
- **FALLA por falta de eco.** Se aplica solo en modo ALARMA. En BARRIDO se toleran huecos sin eco para completar el recorrido, y en MANUAL se muestra `---` sin entrar en FALLA (decisión de diseño; parámetro `APP_FAIL_NOECHO_ALARM_ONLY`).
- **ERR 3.** Se agregó el código `ERR 3` para comandos no permitidos en el modo actual (por ejemplo, cambiar de modo estando en FALLA).
- **Sensor IR adicional.** Se agregó un FC-51 (P1_14) como disparador extra de alarma. No lo pide el enunciado.

## 4. Otros inconvenientes

- **Error angular (M4).** La primera medición con transportador dio un error máximo de 4.0° (0°, 42°, 87°, 134°, 176° para 0°, 45°, 90°, 135°, 180°). Al repetirla llegando siempre desde el mismo sentido, el error máximo fue 1.0° (0°, 44°, 90°, 134°, 180°). La diferencia se atribuye al método de medición y a la holgura del reductor del 28BYJ-48, no a un cambio en el código. El firmware calcula el ángulo por pasos (2048 pasos por vuelta, resolución de unos 0.18°).
- **Terminal serial.** Al teclear comandos a mano en Tera Term, el texto se mezcla con la telemetría que sale cada 500 ms, y escribir sin enviar y reescribir concatena líneas (resulta en `ERR 1`). No es un fallo del firmware. Las líneas impresas justo en el reinicio se pierden en la terminal, por eso los mensajes de arranque de TMR-01 se imprimen después de 2.5 s.
- **Motor.** El driver ULN2003 original se quemó durante el desarrollo y se reemplazó [confirmar].
- **Compilación.** La SDK genera una advertencia de parámetro sin uso en `fsl_str.c`, que se silenció con un `#pragma` en ese archivo.

## 5. Estado de entrega

Código: `APP_SIM_DIST_FROM_POT 0U`, `APP_SONAR_SELFTEST 0U`, `APP_FAIL_NOECHO_COUNT 5U`. Las pruebas pendientes con sensor se podrán completar en una versión posterior (`v1.1`) si se consigue un HC-SR04 funcional.
