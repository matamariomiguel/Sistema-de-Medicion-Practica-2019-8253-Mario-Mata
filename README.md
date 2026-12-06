# SonarStep: sistema de medición y posicionamiento

Práctica 2L C3 2026 (ITLA). Radar ultrasónico sobre la FRDM-MCXA156: un motor paso a paso gira un HC-SR04 y el sistema mide distancias con compensación térmica, y las muestra en un LCD HD44780 de 16x2 (4 bits por GPIO), por UART y como voltaje analógico (DAC).

## Integrantes

| Nombre | Matrícula | Usuario de GitHub | Placa |
|---|---|---|---|
| Mario Miguel | 2019-8253 | matamariomiguel | FRDM-MCXA156 (MCXA156VLL) |

## Hardware

Placa FRDM-MCXA156 (MCXA156VLL), teclado 4x4, LCD 16x2 HD44780 (4 bits por GPIO), HC-SR04 (alimentado a 5 V, ECHO con divisor 1k/2k), motor 28BYJ-48 con ULN2003, potenciómetro 10 kΩ, P3T1755 (en placa), zumbador pasivo. Mapa de pines: ver `docs/mapa_pines.md`.

## Herramientas y versiones

MCUXpresso IDE v25.6.136, SDK 25.06.00, compilación con `-Wall -Wextra`.

## Estructura del repositorio

- `firmware/`: proyecto de MCUXpresso (drivers y aplicación en capas).
- `docs/`: mapa de pines, métricas, pruebas de aceptación, limitaciones e informe de 2 páginas.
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
Respuestas `OK ...` o `ERR n` (1 = comando desconocido, argumento inválido o no permitido en el modo actual, 2 = fuera de rango).
Telemetría: `D,t_ms,ang_deg,dist_cm,temp_c` (`---` si no hay eco).

## Diseño

Capas: drivers (tick, uart, I2C/P3T1755, lcd, keypad, motor, sw2, adc, dac, rgb, sonar) → aplicación (`app_modes`, `app_proto`, `app_ui`, `app_core`) → `main.c`. Las ISR solo marcan banderas y el lazo principal llama a `*_Service(now)` sin esperas bloqueantes. El ECHO se mide por captura de hardware con CTIMER1 a 1 MHz (flanco de subida y de bajada en canales distintos).

## Resultados

Métricas en `docs/metricas.md`, pruebas de aceptación PA-1 a PA-7 en `docs/pruebas_aceptacion.md` y lo que no se pudo completar en `docs/limitaciones.md`.

## Limitaciones conocidas

El HC-SR04 disponible está dañado (ECHO fijo en alto), por lo que no se pudieron medir M1, M2, M3, PA-3 ni PA-5 con eco real. La captura de hardware se validó con un puente TRIG→ECHO. Detalle en `docs/limitaciones.md`.

## Carpeta de OneDrive

https://1drv.ms/f/c/4196df5efd577deb/IgBJSRGAHX2HTKiJwUppSQw2Afrf1ZrLbnMv2sJXzFrI6bk?e=lUQYyv

## Evidencias

Ver `docs/evidencias/`.
