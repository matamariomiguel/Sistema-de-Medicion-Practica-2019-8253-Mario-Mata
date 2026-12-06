#ifndef DAC_APP_H_
#define DAC_APP_H_

#include <stdint.h>
#include <stdbool.h>

void     Dac_Init(void);
void     Dac_SetMillivolts(uint32_t mv);   /* 0..3300 */
void     Dac_SetDistanceCm(uint32_t cm);   /* 0 V = 0 cm ... 3.0 V = 300 cm */
uint32_t Dac_Millivolts(void);

/* Tono de alarma: onda cuadrada por el DAC. Dac_ToneService va en cada vuelta del lazo. */
void     Dac_ToneStart(void);
void     Dac_ToneStop(void);
bool     Dac_ToneActive(void);
void     Dac_ToneService(uint32_t nowMs);

#endif /* DAC_APP_H_ */
