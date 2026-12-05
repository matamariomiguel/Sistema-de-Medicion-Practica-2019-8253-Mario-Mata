/* ===== LCD HD44780, 4 bits, RW a GND: P4_2 a P4_7 ===== */
#define APP_LCD_GPIO          GPIO4
#define APP_LCD_PORT          PORT4
#define APP_LCD_PIN_RS        2U
#define APP_LCD_PIN_E         3U
#define APP_LCD_PIN_D4        4U
#define APP_LCD_PIN_D5        5U
#define APP_LCD_PIN_D6        6U
#define APP_LCD_PIN_D7        7U

/* ===== Teclado 4x4, todo en GPIO2: filas salida, columnas entrada con pull-up ===== */
#define APP_KEY_GPIO          GPIO2
#define APP_KEY_PORT          PORT2
#define APP_KEY_ROW0_PIN      0U
#define APP_KEY_ROW1_PIN      1U
#define APP_KEY_ROW2_PIN      15U
#define APP_KEY_ROW3_PIN      17U
#define APP_KEY_COL0_PIN      19U
#define APP_KEY_COL1_PIN      20U
#define APP_KEY_COL2_PIN      21U
#define APP_KEY_COL3_PIN      23U

/* ===== Motor 28BYJ-48, IN1 a IN4 del driver: P0_18 a P0_21 ===== */
#define APP_MOTOR_GPIO        GPIO0
#define APP_MOTOR_PORT        PORT0
#define APP_MOTOR_PIN_IN1     18U
#define APP_MOTOR_PIN_IN2     19U
#define APP_MOTOR_PIN_IN3     20U
#define APP_MOTOR_PIN_IN4     21U

/* ===== HC-SR04: TRIG por GPIO, ECHO por captura de CTIMER ===== */
#define APP_TRIG_GPIO         GPIO3
#define APP_TRIG_PORT         PORT3
#define APP_TRIG_PIN          22U
#define APP_ECHO_PORT         PORT1
#define APP_ECHO_PIN          8U     /* P1_8 = CT_INP8, funcion alterna 4 */
#define APP_ECHO_MUX          4U
