#ifndef APP_PARAMS_H_
#define APP_PARAMS_H_

/* Parametros de la capa de aplicacion (no dependen de pines). */

/* ---- Arranque ---- */
#define APP_WELCOME_MS             1000U   /* "SonarStep" 1 s al encender */

/* ---- Barrido ---- */
#define APP_SCAN_SETTLE_MS         40U     /* espera tras llegar a un angulo antes de medir */
#define APP_SCAN_MEAS_TIMEOUT_MS   250U    /* si no hay medida en este tiempo, el punto sale como --- */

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

/* ---- FALLA ---- */
#define APP_FAIL_NOECHO_COUNT      5U      /* lecturas seguidas sin eco */
#define APP_FAIL_NOECHO_ALARM_ONLY 1U      /* 1: solo en ALARMA; 0: tambien en MANUAL (nunca en BARRIDO) */
#define APP_FAULT_BLINK_MS         250U    /* parpadeo rojo de 2 Hz */

/* ---- Infrarrojo como disparo adicional de la alarma ---- */
#define APP_IR_TRIGGERS_ALARM      1U

/* ---- Temperatura: refresco periodico del P3T1755 (poner 0 si la LCD falla) ---- */
#define APP_TEMP_REFRESH           1U

/* ---- Telemetria CSV en MANUAL y ALARMA: 0 = en cada medida, N = cada N ms.
        (en BARRIDO siempre se publica un renglon por angulo) ---- */
#define APP_TELEMETRY_PERIOD_MS    500U

/* ---- PRUEBA SIN SENSOR: la distancia se simula con el potenciometro (umbral x 1 cm).
        1 = simulada (la LCD muestra "SIM" y la terminal avisa), 0 = medida real del HC-SR04.
        Poner en 0 para las mediciones reales y la evidencia de la practica. ---- */
#define APP_SIM_DIST_FROM_POT      0U
#define APP_SIM_PERIOD_MS          100U

/* ---- Protocolo UART ---- */
#define APP_MEAS_TIMEOUT_MS        300U    /* tiempo maximo de espera del comando MEAS */

/* ---- LCD ---- */
#define APP_LCD_PERIOD_MS          250U

/* ---- LED RGB de la placa (P3_12 rojo, P3_13 verde, P3_0 azul) ---- */
#define APP_RGB_GPIO               GPIO3
#define APP_RGB_PORT               PORT3
#define APP_RGB_RED_PIN            12U
#define APP_RGB_GREEN_PIN          13U
#define APP_RGB_BLUE_PIN           0U
#define APP_RGB_ACTIVE_LOW         1U      /* 1: el LED enciende con nivel bajo */

/* ---- Autotest de la captura por hardware (TMR-01) ----
   1 = al arrancar genera un pulso en TRIG y lo mide por el pin ECHO (requiere un puente
       TRIG -> ECHO y el sensor desconectado). Con el sensor real puesto, dejar en 0. */
#ifndef APP_SONAR_SELFTEST
#define APP_SONAR_SELFTEST       0U
#endif
#define APP_SONAR_SELFTEST_US    500U

#endif /* APP_PARAMS_H_ */
