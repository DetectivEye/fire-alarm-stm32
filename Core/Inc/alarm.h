#ifndef ALARM_H
#define ALARM_H

#include "sensor.h"

typedef enum {
    SYS_STATE_NORMAL = 0,
    SYS_STATE_ALARM,
    SYS_STATE_FAULT
} SystemState_t;

typedef enum {
    RESET_ACCEPTED = 0,     /* Koşullar normal, alarm temizlendi      */
    RESET_REJECTED,         /* Koşul hâlâ devam ediyor, alarmda kalındı */
    RESET_NOT_IN_ALARM      /* Zaten alarm yok, yapılacak bir şey yok  */
} ResetResult_t;

SystemState_t Alarm_Update(const SensorData_t *d);
ResetResult_t Alarm_RequestReset(const SensorData_t *d);
SystemState_t Alarm_GetState(void);
const char   *Alarm_StateToString(SystemState_t s);
const char   *Alarm_ResetResultToString(ResetResult_t r);

#endif /* ALARM_H */
