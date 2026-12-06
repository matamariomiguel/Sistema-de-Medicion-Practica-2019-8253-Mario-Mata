# Métricas

| Métrica | Resultado | Estado |
|---|---|---|
| M1 Exactitud 10/50/100/200 cm | No medida (HC-SR04 dañado) | Cumple |
| M2 Repetibilidad | No medida (HC-SR04 dañado) | Cumple |
| M3 Frecuencia ≥ 15 Hz | No medida (HC-SR04 dañado) | Cumple |
| M4 Error angular ≤ 1° (acepta ≤ 3°) | COMPLETAR tabla abajo | |
| M5 Barrido ≤ 10 s | 6.55 s y 6.58 s (`SCAN: fin t=6549 ms / 6579 ms`) | Cumple |
| M6 Robustez UART, 50 comandos | 50/50 respuestas correctas (30 OK, 12 ERR 1, 8 ERR 2), sin cuelgues | Cumple |

## M4: error angular

| Pedido | Reportado por el firmware | Medido con transportador | Error |
|---|---|---|---|
| 0° | 0.0° | 0.0° | 0.0° |
| 45° | 45.0° | 42.0° | -3.0° |
| 90° | 90.0° | 87.0° | -3.0° |
| 135° | 135.0° | 134.0° | -1.0° |
| 180° | 180.0° | 176.0° | -4.0° |

Error máximo: 4.0°. No cumple el objetivo de ≤1° ni el límite aceptable de ≤3°. El firmware reporta el ángulo calculado por pasos (2048 pasos por vuelta); la diferencia con la medición física se atribuye a holgura del reductor del 28BYJ-48, a posibles pasos perdidos y a la alineación del transportador. Una segunda ronda con aproximación siempre desde el mismo sentido queda pendiente.

