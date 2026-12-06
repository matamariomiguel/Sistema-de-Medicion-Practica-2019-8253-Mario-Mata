#ifndef APP_UI_H_
#define APP_UI_H_

#include <stdint.h>

/* Interfaz local: teclado matricial y LCD.
   Teclas: A = MANUAL, B = BARRIDO, C = ALARMA, D = FALLA (paro).
   En MANUAL: digitos + # = ir a ese angulo, * = borrar.  En FALLA: * = salir. */
void Ui_Init(void);
void Ui_Service(uint32_t nowMs);

#endif /* APP_UI_H_ */
