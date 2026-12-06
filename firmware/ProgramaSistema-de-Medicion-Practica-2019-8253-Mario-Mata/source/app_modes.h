#ifndef APP_MODES_H_
#define APP_MODES_H_

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* Maquina de estados del sistema: BIENVENIDA -> MANUAL / BARRIDO / ALARMA / FALLA */
typedef enum
{
    MODE_WELCOME = 0,
    MODE_MANUAL,
    MODE_SCAN,
    MODE_ALARM,
    MODE_FAULT
} app_mode_t;

void        Modes_Init(void);
void        Modes_Service(uint32_t nowMs);

app_mode_t  Modes_Get(void);
const char *Modes_Name(void);                 /* "MAN", "SCAN", "ALARM", "FALLA", "INIT" */

bool        Modes_Set(app_mode_t m);          /* solo MANUAL, SCAN o ALARM; false si no se puede */
int         Modes_GoTo(uint32_t deg);         /* 0 = OK, 2 = fuera de rango, 3 = no permitido en este modo */
void        Modes_Fault(const char *reason);  /* entra a FALLA: motor apagado, LED rojo parpadeando */
void        Modes_Reset(void);                /* sale de FALLA (o de cualquier modo) a MANUAL */

const char *Modes_FaultReason(void);
bool        Modes_IsSim(void);                /* true si la distancia es simulada */
bool        Modes_HaveDist(void);             /* la ultima lectura fue valida */
uint32_t    Modes_DistMm(void);
uint32_t    Modes_MeasSeq(void);              /* sube con cada intento de medida (valido o sin eco) */
bool        Modes_Alarm(void);
uint32_t    Modes_NoEchoCount(void);

void        Modes_FormatTemp(char *buf, size_t n);   /* "25.5" */
void        Modes_EmitCsv(bool withDist);            /* D,t_ms,ang_deg,dist_cm,temp_c */

#endif /* APP_MODES_H_ */
