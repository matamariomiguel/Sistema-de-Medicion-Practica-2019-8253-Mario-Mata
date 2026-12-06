# SonarStep: sistema de medición y posicionamiento

Práctica 2L C3 2026. Radar ultrasónico sobre la FRDM-MCXA156: un motor paso a paso gira un HC-SR04 y el sistema mide distancias con compensación térmica, y las muestra en un LCD HD44780, por UART y como voltaje analógico (DAC).

## Integrantes
| Nombre | Matrícula | Usuario de GitHub | Placa |
|---|---|---|---|
| Mario Miguel | 2019-8253 | matamariomiguel | FRDM-MCXA156 (MCXA156VLL) |

## Hardware
Placa FRDM-MCXA156 (MCXA156VLL), teclado 4x4, LCD 16x2 HD44780 (4 bits), HC-SR04, motor 28BYJ-48 con ULN2003, potenciómetro 10 kΩ, P3T1755 (en placa), zumbador pasivo.
Mapa de pines: ver `docs/mapa_pines.md`.

## Herramientas y versiones
MCUXpresso IDE v25.6.136, SDK v25.6.136, compilación con `-Wall -Wextra`.

## Estructura del repositorio
- `firmware/`: proyecto de MCUXpresso (drivers y aplicación en capas).
- `docs/`: mapa de pines, esquema de conexiones e informe de 2 páginas.
- `datos/`: datos crudos en CSV de las métricas M1 a M6.
- `evidencias/`: capturas, fotos del montaje y registros de la UART.

## Compilación y ejecución
1. Abrir `firmware/` en MCUXpresso IDE.
2. Compilar en Debug y cargar con la sonda MCU-Link.
3. Abrir la terminal serial a 115200 8N1.

## Protocolo UART
Comandos: MODE MAN, MODE SCAN, MODE ALARM, GOTO <grados>, MEAS, TEMP, STATUS, STOP, RESET. Telemetría: `D,t_ms,ang_deg,dist_cm,temp_c`.

## Resultados
Métricas en `docs/metricas.md` y pruebas de aceptación PA-1 a PA-7 en `docs/pruebas_aceptacion.md`.

## Carpeta de OneDrive
https://1drv.ms/f/c/4196df5efd577deb/IgBJSRGAHX2HTKiJwUppSQw2Afrf1ZrLbnMv2sJXzFrI6bk?e=lUQYyv

## Evidencias
Ver `docs/evidencias/`.
