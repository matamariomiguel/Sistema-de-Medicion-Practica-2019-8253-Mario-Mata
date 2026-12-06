#ifndef MOTOR_APP_H_
#define MOTOR_APP_H_

#include <stdint.h>
#include <stdbool.h>

#define MOTOR_STEPS_PER_REV   2048U    /* 28BYJ-48 en paso completo */

void     Motor_Init(void);                 /* la posicion actual pasa a ser 0 grados */
bool     Motor_GoToDeg(uint32_t deg);      /* 0 a 180; false si esta fuera de rango */
void     Motor_StopNow(void);              /* seguro desde una ISR: para y apaga las bobinas */
bool     Motor_IsMoving(void);
bool     Motor_TakeArrived(void);          /* true una vez cuando termina un movimiento */
uint32_t Motor_AngleDeg10(void);           /* angulo actual en decimas de grado */
int32_t  Motor_PositionSteps(void);
uint32_t Motor_StepCount(void);            /* pasos totales dados */

#endif /* MOTOR_APP_H_ */
