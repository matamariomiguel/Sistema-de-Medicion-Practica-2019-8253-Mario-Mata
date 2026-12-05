#ifndef ADC_APP_H_
#define ADC_APP_H_

#include <stdint.h>
#include <stdbool.h>

void     Adc_Init(void);
void     Adc_Service(uint32_t nowMs);   /* lectura sin bloquear, cada 100 ms */
uint32_t Adc_Raw(void);                 /* 0..65535 (16 bits) */
uint32_t Adc_Millivolts(void);          /* 0..3300 mV */

#endif /* ADC_APP_H_ */
