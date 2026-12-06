# SonarStep: sistema de medición y posicionamiento

Práctica 2L C3 2026 (ITLA). Radar ultrasónico sobre la FRDM-MCXA156: un motor paso a paso gira un HC-SR04 y el sistema mide distancias con compensación térmica, y las muestra en un LCD 16x2 (por I2C), por UART y como voltaje analógico (DAC).

## Integrantes

| Nombre | Matrícula | Usuario de GitHub | Placa |
|---|---|---|---|
| Mario Miguel | 2019-8253 | matamariomiguel | FRDM-MCXA156 (MCXA156VLL) |

## Hardware

Placa FRDM-MCXA156 (MCXA156VLL), teclado 4x4, LCD 16x2 con backpack PCF8574 por I2C (0x27), HC-SR04 (alimentado a 3.3 V, ECHO con divisor 1k/2k), motor 28BYJ-48 con ULN2003, potenciómetro 10 kΩ, P3T1755 (en placa), zumbador pasivo, sensor IR FC-51 (disparador adicional de alarma). Mapa de pines: ver `docs/mapa_pines.md`.

## Herramientas y versiones

MCUXpresso IDE v25.6.136, SDK 25.06.00, compilación con `-Wall -Wextra`.

## Estructura del repositorio

- `firmware/`: proyecto de MCUXpresso (drivers y aplicación en capas).
- `docs/`: mapa de pines, métricas, pruebas de aceptación e informe de 2 páginas.
- `docs/evidencias/`: capturas, fotos del montaje y registros de la UART.
- `docs/pines/`: tabla de pines exportada de ConfigTools.
- `datos/`: datos crudos en CSV de las métricas.

## Compilación y ejecución

1. Abrir `firmware/` en MCUXpresso IDE.
2. Compilar en Debug y cargar con la sonda MCU-Link.
3. Abrir la terminal serial a 115200 8N1.

## Modos

| Modo | Activación | Función |
|---|---|---|
| MANUAL | tecla A / `MODE MAN` | ángulo 0..180 con teclado (dígitos + `#`) o `GOTO <deg>` |
| BARRIDO | tecla B / `MODE SCAN` | 0..180 en pasos de 5°, una lectura por ángulo por UART |
| ALARMA | tecla C / `MODE ALARM` | motor fijo; distancia < umbral del potenciómetro (5..200 cm) → tono DAC + LED rojo |
| FALLA | tecla D / SW2 / `STOP` / 5 lecturas sin eco | motor apagado, LED rojo parpadeando; salir con `*` o `RESET` |

## Protocolo UART

LPUART0, 115200 8N1, líneas terminadas en CRLF. Comandos: `MODE MAN|SCAN|ALARM`, `GOTO <0..180>`, `MEAS`, `TEMP`, `STATUS`, `STOP`, `RESET`.
Respuestas `OK ...` o `ERR n` (1 = desconocido o argumento inválido, 2 = fuera de rango, 3 = no permitido en el modo actual).
Telemetría: `D,t_ms,ang_deg,dist_cm,temp_c` (`---` si no hay eco).

## Diseño

Capas: drivers (tick, uart, I2C/P3T1755, lcd, keypad, motor, sw2, adc, dac, ir, rgb, sonar) → aplicación (`app_modes`, `app_proto`, `app_ui`, `app_core`) → `main.c`. Las ISR solo marcan banderas y el lazo principal llama a `*_Service(now)` sin esperas bloqueantes. El ECHO se mide por captura de hardware con CTIMER1 a 1 MHz (flanco de subida y de bajada en canales distintos).

## Resultados

Métricas en `docs/metricas.md` y pruebas de aceptación PA-1 a PA-7 en `docs/pruebas_aceptacion.md`.

## Limitaciones conocidas

- El HC-SR04 disponible está dañado (ECHO fijo en alto). No se pudieron medir M1, M2, M3 ni PA-3/PA-5 con objetos reales. La captura de hardware se validó con un puente TRIG→ECHO (500 µs generados, 500 µs medidos). Sin eco el sistema muestra `D:---.-cm`, como pide PA-4.
- El LCD del proyecto es I2C (PCF8574), no HD44780 por GPIO de 4 bits (GPIO-02): desviación a consultar con el profesor.

## Carpeta de OneDrive

https://1drv.ms/f/c/4196df5efd577deb/IgBJSRGAHX2HTKiJwUppSQw2Afrf1ZrLbnMv2sJXzFrI6bk?e=lUQYyv

## Evidencias

Ver `docs/evidencias/`.
