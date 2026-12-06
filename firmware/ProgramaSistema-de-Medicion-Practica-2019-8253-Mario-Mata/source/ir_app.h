#ifndef IR_APP_H_
#define IR_APP_H_

#include <stdint.h>
#include <stdbool.h>

/* Sensor infrarrojo digital de obstaculo (tipo FC-51).
   La salida OUT baja a 0 cuando detecta un objeto (activo en bajo). */
void     Ir_Init(void);
void     Ir_Service(uint32_t nowMs);   /* antirrebote por tiempo, sin bloqueos */
bool     Ir_Detected(void);            /* true = hay objeto (estado estable) */
bool     Ir_TakeChanged(void);         /* true una vez por cada cambio de estado */
uint32_t Ir_ChangeCount(void);

#endif /* IR_APP_H_ */
