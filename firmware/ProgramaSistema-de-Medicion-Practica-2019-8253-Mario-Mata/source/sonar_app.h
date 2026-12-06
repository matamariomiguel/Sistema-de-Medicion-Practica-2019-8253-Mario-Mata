#ifndef SONAR_APP_H_
#define SONAR_APP_H_

#include <stdint.h>
#include <stdbool.h>

void     Sonar_Init(void);
void     Sonar_Service(uint32_t nowMs, int32_t tempCentiC);
bool     Sonar_Take(uint32_t *mm);
uint32_t Sonar_LastMm(void);
uint32_t Sonar_LastPulseUs(void);
uint32_t Sonar_TimeoutCount(void);
uint32_t Sonar_RangeErrorCount(void);
uint32_t Sonar_EdgeCount(void);
bool     Sonar_EchoLevel(void);

/* TMR-01: 1 si el ancho del ECHO se mide con captura por hardware de CTIMER1 */
bool     Sonar_HwCapture(void);
/* ALT del pin ECHO que se esta usando para la captura */
uint32_t Sonar_EchoAlt(void);

/* Autotest de captura con un puente TRIG -> ECHO (sensor desconectado).
   Genera un pulso de pulseUs microsegundos (maximo 900) en TRIG, lo mide con la
   captura por hardware y prueba los ALT 1 a 15 del pin ECHO.
   Devuelve el ALT que funciona (1 a 15) y deja *measuredUs con el ancho medido.
   Devuelve -1 si no se capturo nada en ningun ALT. */
int32_t  Sonar_CaptureSelfTest(uint32_t pulseUs, uint32_t *measuredUs);

/* Comprueba solo el cableado: TRIG alto/bajo debe verse en el pin ECHO leido como GPIO.
   Devuelve true si el puente TRIG -> ECHO esta bien conectado. */
bool     Sonar_WiringCheck(void);
/* Niveles leidos en ECHO durante WiringCheck: bit0 = con TRIG alto, bit1 = con TRIG bajo */
uint32_t Sonar_WiringLevels(void);
/* Mascara de ALT (bit n = ALT n) en los que el CTIMER vio algun flanco durante el autotest.
   0 = el hardware de captura no vio nada en ningun ALT. */
uint32_t Sonar_SelfTestEdges(void);
/* true si, con el ALT encontrado, la interrupcion de captura tambien se disparo */
bool     Sonar_SelfTestIsrOk(void);

/* Prueba manual: fija TRIG en alto o bajo y detiene las mediciones */
void     Sonar_TestTrig(bool level);
void     Sonar_TestExit(void);

#endif /* SONAR_APP_H_ */
