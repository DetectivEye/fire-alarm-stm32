#include "app.h"
#include "config.h"
#include "sensor.h"
#include "alarm.h"
#include "report.h"
#include "sim.h"
#include "main.h"

static uint32_t uptime_s = 0;   /* Açılıştan beri geçen saniye */

/* Sistem durumuna göre LED ve buzzer'ı sür */
static void Outputs_Update(SystemState_t state)
{
    switch (state) {
    case SYS_STATE_ALARM:
        HAL_GPIO_WritePin(LED_ALARM_GPIO_Port, LED_ALARM_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(BUZZER_GPIO_Port,    BUZZER_Pin,    GPIO_PIN_SET);
        break;

    case SYS_STATE_FAULT:
        HAL_GPIO_TogglePin(LED_ALARM_GPIO_Port, LED_ALARM_Pin);   /* Yanıp söner */
        HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);
        break;

    case SYS_STATE_NORMAL:
    default:
        HAL_GPIO_WritePin(LED_ALARM_GPIO_Port, LED_ALARM_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(BUZZER_GPIO_Port,    BUZZER_Pin,    GPIO_PIN_RESET);
        break;
    }
}

void App_Init(void)
{
    Report_Banner();
    Sensor_Init();
}

/* Her saniye bir kez çağrılır */
SystemState_t App_Tick(bool reset_button)
{
    SensorData_t  data;
    SystemState_t state;
    bool          reset_req = reset_button;

#if SIMULATION_MODE
    /* Yeni bir senaryo adımı başladıysa açıklamasını yazdır */
    const char *note = Sim_GetNote();
    if (note != NULL) {
        Report_Event(uptime_s, "SIM", note);
    }
    reset_req = reset_req || Sim_IsResetPressed();
#endif

    /* 1. Sensörleri oku */
    Sensor_Update(&data);

    /* 2. Durumu güncelle */
    state = Alarm_Update(&data);

    /* 3. Reset isteği varsa işle */
    if (reset_req) {
        ResetResult_t r = Alarm_RequestReset(&data);
        Report_Event(uptime_s, "RESET", Alarm_ResetResultToString(r));
        state = Alarm_GetState();
    }

    /* 4. Çıkışları sür */
    Outputs_Update(state);

    /* 5. UART'tan raporla */
    Report_Status(uptime_s, &data, state);

#if SIMULATION_MODE
    Sim_Advance();
#endif
    uptime_s++;
    return state;
}
