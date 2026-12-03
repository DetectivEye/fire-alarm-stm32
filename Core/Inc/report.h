#ifndef REPORT_H
#define REPORT_H

#include <stdint.h>
#include "sensor.h"
#include "alarm.h"

void Report_Banner(void);
void Report_Status(uint32_t t_s, const SensorData_t *d, SystemState_t s);
void Report_Event(uint32_t t_s, const char *tag, const char *msg);

#endif /* REPORT_H */
