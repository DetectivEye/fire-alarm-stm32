#ifndef SENSOR_H
#define SENSOR_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint16_t smoke_raw;    /* Ham ADC (0-4095)              */
    uint16_t temp_raw;
    uint8_t  smoke_pct;    /* Duman yoğunluğu, %            */
    int16_t  temp_x10;     /* Sıcaklık x10 (570 = 57.0 °C)  */
    bool     smoke_fault;  /* Duman sensörü arızalı mı?     */
    bool     temp_fault;   /* Sıcaklık sensörü arızalı mı?  */
} SensorData_t;

void Sensor_Init(void);
void Sensor_Update(SensorData_t *data);

#endif /* SENSOR_H */
