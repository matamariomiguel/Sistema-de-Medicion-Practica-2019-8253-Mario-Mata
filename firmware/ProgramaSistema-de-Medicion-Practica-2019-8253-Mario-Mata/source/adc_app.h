#ifndef ADC_APP_H_
#define ADC_APP_H_

#include <stdint.h>
#include <stdbool.h>

void     Adc_Init(void);
void     Adc_Service(uint32_t nowMs);   /* una muestra cada APP_ADC_PERIOD_MS, sin bloquear */
uint32_t Adc_Raw(void);                 /* ultima muestra, 0..65535 */
uint32_t Adc_AverageRaw(void);          /* promedio movil de 8 muestras */
uint32_t Adc_Millivolts(void);          /* promedio en mV, 0..3300 */
uint32_t Adc_ThresholdCm(void);         /* umbral de alarma, 5..200 cm */

#endif /* ADC_APP_H_ */
