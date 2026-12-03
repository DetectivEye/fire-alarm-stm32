#include "report.h"
#include "config.h"
#include "usart.h"
#include "main.h"
#include <stdio.h>
#include <string.h>

#define REPORT_BUF_SIZE  128

static void UartSend(const char *s)
{
    HAL_UART_Transmit(&huart2, (uint8_t *)s, (uint16_t)strlen(s), 100);
}

void Report_Banner(void)
{
    char buf[REPORT_BUF_SIZE];

    UartSend("\r\n=== Fire Detection & Alarm System (STM32F401) ===\r\n");
#if SIMULATION_MODE
    UartSend("Mode: SIMULATION\r\n");
#else
    UartSend("Mode: HARDWARE (ADC)\r\n");
#endif
    snprintf(buf, sizeof(buf),
             "Thresholds: TEMP > %d.%dC, SMOKE > %u%%, confirm = %u samples\r\n\r\n",
             TEMP_ALARM_THRESHOLD_X10 / 10, TEMP_ALARM_THRESHOLD_X10 % 10,
             (unsigned)SMOKE_ALARM_THRESHOLD_PCT, (unsigned)ALARM_CONFIRM_COUNT);
    UartSend(buf);
}

void Report_Status(uint32_t t_s, const SensorData_t *d, SystemState_t s)
{
    char buf[REPORT_BUF_SIZE];
    char smoke[12];
    char temp[12];

    /* Arızalı sensörün değeri yerine FAULT yazılır */
    if (d->smoke_fault) {
        snprintf(smoke, sizeof(smoke), "FAULT");
    } else {
        snprintf(smoke, sizeof(smoke), "%u%%", (unsigned)d->smoke_pct);
    }

    if (d->temp_fault) {
        snprintf(temp, sizeof(temp), "FAULT");
    } else {
        snprintf(temp, sizeof(temp), "%d.%dC", d->temp_x10 / 10, d->temp_x10 % 10);
    }

    /* Çıkış pinlerinin gerçek durumunu oku */
    int led = (HAL_GPIO_ReadPin(LED_ALARM_GPIO_Port, LED_ALARM_Pin) == GPIO_PIN_SET);
    int buz = (HAL_GPIO_ReadPin(BUZZER_GPIO_Port,    BUZZER_Pin)    == GPIO_PIN_SET);

    snprintf(buf, sizeof(buf),
             "[t=%3lus] SMOKE=%-6s TEMP=%-7s STATE=%-6s LED=%-3s BUZ=%s\r\n",
             (unsigned long)t_s, smoke, temp, Alarm_StateToString(s),
             led ? "ON" : "OFF", buz ? "ON" : "OFF");
    UartSend(buf);
}

void Report_Event(uint32_t t_s, const char *tag, const char *msg)
{
    char buf[REPORT_BUF_SIZE];

    snprintf(buf, sizeof(buf), "[t=%3lus] %s: %s\r\n", (unsigned long)t_s, tag, msg);
    UartSend(buf);
}
