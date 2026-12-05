#ifndef DAC_APP_H_
#define DAC_APP_H_

#include <stdint.h>

void     Dac_Init(void);
void     Dac_SetMillivolts(uint32_t mv);   /* 0..3300 */
uint32_t Dac_Millivolts(void);

#endif /* DAC_APP_H_ */
