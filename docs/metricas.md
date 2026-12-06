# Métricas

| Métrica | Resultado | Estado |
|---|---|---|
| M1 Exactitud 10/50/100/200 cm | No medida (HC-SR04 dañado) | Pendiente |
| M2 Repetibilidad | No medida (HC-SR04 dañado) | Pendiente |
| M3 Frecuencia ≥ 15 Hz | No medida con eco real. Ciclo de sonar de 60 ms (≈16.7 Hz) por diseño | Sin verificar |
| M4 Error angular ≤ 1° (acepta ≤ 3°) | Error máximo 1.0° (ronda 2) | Cumple |
| M5 Barrido ≤ 10 s | 6.55 s y 6.58 s (`SCAN: fin t=6549 ms / 6579 ms`) | Cumple |
| M6 Robustez UART, 50 comandos | 50/50 respuestas correctas (30 OK, 12 ERR 1, 8 ERR 2), sin cuelgues | Cumple |

## M4: error angular

Medición con transportador. Ronda 1: ángulos medidos sin fijar el sentido de aproximación. Ronda 2: llegando siempre desde el mismo lado y leyendo de frente.

| Pedido | Reportado por el firmware | Medido ronda 1 | Error ronda 1 | Medido ronda 2 | Error ronda 2 |
|---|---|---|---|---|---|
| 0° | 0.0° | 0.0° | 0.0° | 0.0° | 0.0° |
| 45° | 45.0° | 42.0° | -3.0° | 44.0° | -1.0° |
| 90° | 90.0° | 87.0° | -3.0° | 90.0° | 0.0° |
| 135° | 135.0° | 134.0° | -1.0° | 134.0° | -1.0° |
| 180° | 180.0° | 176.0° | -4.0° | 180.0° | 0.0° |

Error máximo ronda 2: 1.0°, dentro del objetivo (≤1°). El firmware calcula el ángulo por pasos (2048 pasos por vuelta).


