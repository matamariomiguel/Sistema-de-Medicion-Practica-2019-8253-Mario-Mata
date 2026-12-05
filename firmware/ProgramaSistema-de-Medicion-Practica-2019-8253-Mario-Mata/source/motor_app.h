#ifndef MOTOR_APP_H_
#define MOTOR_APP_H_

#include <stdint.h>

void     Motor_Init(void);
void     Motor_Service(uint32_t nowMs);
void     Motor_Start(int32_t dir);     /* +1 adelante, -1 atras */
void     Motor_Stop(void);
int32_t  Motor_State(void);            /* +1, -1 o 0 (detenido) */
uint32_t Motor_Steps(void);

#endif /* MOTOR_APP_H_ */
