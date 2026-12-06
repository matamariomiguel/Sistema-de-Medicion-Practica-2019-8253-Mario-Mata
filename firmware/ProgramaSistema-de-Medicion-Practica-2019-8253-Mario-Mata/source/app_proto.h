#ifndef APP_PROTO_H_
#define APP_PROTO_H_

#include <stdint.h>

/* Protocolo de comandos por UART (ASCII, lineas terminadas en \r\n):
     MODE MAN|SCAN|ALARM   GOTO <grados>   MEAS   TEMP   STATUS   STOP   RESET
   Respuestas: OK, ERR 1 (comando desconocido o mal formado),
               ERR 2 (valor fuera de rango), ERR 3 (no permitido en el modo actual). */
void Proto_Init(void);
void Proto_Service(uint32_t nowMs);

#endif /* APP_PROTO_H_ */
