#include "sensor.h"
#include "config.h"
#include "adc.h"
#include "sim.h"

/* DMA'nın arka planda sürekli güncellediği dizi:
 * [0] = duman (Rank 1, IN0), [1] = sıcaklık (Rank 2, IN1)
 * volatile: Değeri CPU dışında (DMA) değiştiği için derleyici optimize etmesin */
static volatile uint16_t adc_buf[2];

void Sensor_Init(void)
{
    HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_buf, 2);
}

/* Bölmeden önce bölenin yarısı eklenir: tam sayı bölmede
 * aşağı yuvarlama yerine en yakın değere yuvarlama sağlar. */
static uint8_t RawToSmokePct(uint16_t raw)
{
    return (uint8_t)(((uint32_t)raw * 100U + ADC_MAX_VALUE / 2U) / ADC_MAX_VALUE);
}

static int16_t RawToTempX10(uint16_t raw)
{
    uint32_t mv = ((uint32_t)raw * ADC_VREF_MV + ADC_MAX_VALUE / 2U) / ADC_MAX_VALUE;  /* ADC -> mV     */
    return (int16_t)((mv * 10U) / TEMP_MV_PER_DEG);                                   /* mV  -> °C x10 */
}

static bool IsRawOutOfRange(uint16_t raw)
{
    return (raw < ADC_FAULT_LOW) || (raw > ADC_FAULT_HIGH);
}

void Sensor_Update(SensorData_t *d)
{
    /* 1. Ham değerleri al */
#if SIMULATION_MODE
    d->smoke_raw = Sim_GetSmokeRaw();
    d->temp_raw  = Sim_GetTempRaw();
#else
    d->smoke_raw = adc_buf[0];
    d->temp_raw  = adc_buf[1];
#endif

    /* 2. Fiziksel birime çevir */
    d->smoke_pct = RawToSmokePct(d->smoke_raw);
    d->temp_x10  = RawToTempX10(d->temp_raw);

    /* 3. Arıza kontrolü: açık/kısa devre + fiziksel olarak imkansız değer */
    d->smoke_fault = IsRawOutOfRange(d->smoke_raw);
    d->temp_fault  = IsRawOutOfRange(d->temp_raw) ||
                     (d->temp_x10 > TEMP_VALID_MAX_X10);
}
