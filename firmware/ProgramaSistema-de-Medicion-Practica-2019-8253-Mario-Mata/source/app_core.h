#ifndef APP_CORE_H_
#define APP_CORE_H_

#include <stdint.h>
#include <stdbool.h>

/* Capa de aplicacion. Inicializa los drivers y ejecuta la logica del sistema.
   main.c solo llama a estas dos funciones. */
void App_Init(void);
void App_Service(uint32_t nowMs);   /* llamar en cada vuelta del lazo principal */

#endif /* APP_CORE_H_ */
