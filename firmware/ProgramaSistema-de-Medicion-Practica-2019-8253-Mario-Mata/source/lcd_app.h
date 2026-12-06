#ifndef LCD_APP_H_
#define LCD_APP_H_

#include <stdint.h>
#include <stdbool.h>

/* Driver propio del LCD HD44780 de 16x2 en modo de 4 bits por GPIO (GPIO-02).
   Pines: RS=P4_2, E=P4_3, D4=P4_4, D5=P4_5, D6=P4_6, D7=P4_7. RW a GND. */
void     Lcd_Init(void);
void     Lcd_Service(uint32_t nowMs);             /* procesa la cola, un byte por ms */
bool     Lcd_Print(uint8_t row, const char *text);/* row 0 o 1, hasta 16 caracteres */
uint32_t Lcd_ErrorCount(void);                    /* siempre 0 (no hay bus que falle) */

#endif /* LCD_APP_H_ */
