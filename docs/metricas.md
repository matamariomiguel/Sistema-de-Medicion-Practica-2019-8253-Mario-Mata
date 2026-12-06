# Pruebas de aceptación

| Prueba | Resultado | Evidencia |
|---|---|---|
| PA-1 Arranque (`SonarStep` 1 s, motor 0°, MANUAL) | Pasa | `evidencias/PA-1_arranque_SonarStep.jpg` |
| PA-2 Teclado y motor (ángulo + `#`, 200 rechazado con ERR 2) | Pasa | `evidencias/PA-2_terminal.txt`, fotos |
| PA-3 Distancia real | No realizada: HC-SR04 dañado | |
| PA-4 Sin eco (`D:---.-cm`, `---` por UART, sigue en MANUAL) | Pasa | `evidencias/PA-4_sin_eco.jpg` |
| PA-5 Alarma por distancia del sonar | No realizada: HC-SR04 dañado | |
| PA-6 Alarma (tono DAC + LED rojo) con el sensor IR | pasa | `evidencias/PA-6_terminal.txt` |
| PA-7 SW2 durante el barrido: motor detenido, FALLA, salida con `*`/`RESET` | Pasa | `evidencias/PA-7_*` |
| FALLA por 5 lecturas sin eco | Pasa | `evidencias/FALLA_sin_eco_terminal.txt` |
| TMR-01 captura de hardware (500 µs generados / 500 µs medidos) | Pasa | `evidencias/TMR-01_captura_hw.txt` |


las demas evidencias subidas en video
