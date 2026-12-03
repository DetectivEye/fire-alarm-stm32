/* PC üzerinde simülasyon testi.
 * Firmware ile aynı modülleri (app, sensor, alarm, report, sim) derler,
 * senaryoyu saniye saniye çalıştırır ve her saniyedeki durumu beklenen
 * durumla karşılaştırır. Uyuşmazlık varsa hata koduyla çıkar. */
#include <stdio.h>
#include "stm32_hal_mock.h"
#include "app.h"

GPIO_TypeDef      mock_gpioa, mock_gpiob;
ADC_HandleTypeDef  hadc1;
UART_HandleTypeDef huart2;

#define N  SYS_STATE_NORMAL
#define A  SYS_STATE_ALARM
#define F  SYS_STATE_FAULT

/* Senaryoya göre her saniyede beklenen sistem durumu (sim.c ile uyumlu) */
static const SystemState_t expected[] = {
    N, N, N, N, N,      /* t=0-4   normal                                */
    N,                  /* t=5     tek sıçrama, filtrelenmeli            */
    N, N,               /* t=6-7   normal                                */
    N, N, A,            /* t=8-10  3. ölçümde ALARM                      */
    A, A,               /* t=11-12 reset reddedilmeli                    */
    A, A, A,            /* t=13-15 mandallı kalmalı                      */
    N, N,               /* t=16-17 reset kabul                           */
    F, F, F, F,         /* t=18-21 duman sensörü kopuk                   */
    N, N, N,            /* t=22-24 arıza kendiliğinden kalkar            */
    N, N, A, A,         /* t=25-28 duman: 3. ölçümde ALARM               */
    N, N, N             /* t=29-31 reset kabul                           */
};
#define TEST_LEN  (sizeof(expected) / sizeof(expected[0]))

int main(void)
{
    unsigned errors = 0;

    App_Init();
    for (unsigned t = 0; t < TEST_LEN; t++) {
        SystemState_t s = App_Tick(false);
        if (s != expected[t]) {
            printf("  !! MISMATCH at t=%u: expected %s, got %s\n",
                   t, Alarm_StateToString(expected[t]), Alarm_StateToString(s));
            errors++;
        }
    }

    printf("\n==== %u/%u seconds OK -> %s ====\n",
           (unsigned)(TEST_LEN - errors), (unsigned)TEST_LEN,
           errors ? "TEST FAILED" : "TEST PASSED");
    return errors ? 1 : 0;
}
