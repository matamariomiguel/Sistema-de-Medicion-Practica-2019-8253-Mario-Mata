#ifndef APP_PARAMS_H_
#define APP_PARAMS_H_

/* Parametros de la capa de aplicacion (no dependen de pines). */

/* ---- Umbral del potenciometro (ADC) ---- */
#define APP_THR_MIN_CM             5U
#define APP_THR_MAX_CM             200U
#define APP_ADC_AVG_SAMPLES        8U      /* promedio movil de 8 muestras */
#define APP_ADC_PERIOD_MS          20U

/* ---- DAC: 0 V = 0 cm, 3.0 V = 300 cm ---- */
#define APP_DAC_FULL_SCALE_CM      300U
#define APP_DAC_FULL_SCALE_MV      3000U
#define APP_TONE_HIGH_MV           2000U   /* amplitud del tono de alarma */
#define APP_TONE_HALF_MS           1U      /* semiperiodo: 1 ms = tono de 500 Hz */

#endif /* APP_PARAMS_H_ */
