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

/* Prueba manual: fija TRIG en alto o bajo y detiene las mediciones */
void     Sonar_TestTrig(bool level);
void     Sonar_TestExit(void);

#endif /* SONAR_APP_H_ */
