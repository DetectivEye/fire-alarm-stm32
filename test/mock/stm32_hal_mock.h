/* PC üzerinde test için STM32 HAL'ın küçük bir taklidi (mock).
 * Sadece projede kullanılan fonksiyonlar var. */
#ifndef STM32_HAL_MOCK_H
#define STM32_HAL_MOCK_H

#include <stdint.h>
#include <stdio.h>

typedef enum { GPIO_PIN_RESET = 0, GPIO_PIN_SET } GPIO_PinState;
typedef struct { GPIO_PinState pin[16]; } GPIO_TypeDef;
typedef struct { int unused; } ADC_HandleTypeDef;
typedef struct { int unused; } UART_HandleTypeDef;

extern GPIO_TypeDef mock_gpioa, mock_gpiob;

/* main.h'deki pin isimleri */
#define LED_ALARM_GPIO_Port  (&mock_gpioa)
#define LED_ALARM_Pin        5
#define BUZZER_GPIO_Port     (&mock_gpiob)
#define BUZZER_Pin           0

static inline GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *p, uint16_t n)
{ return p->pin[n]; }

static inline void HAL_GPIO_WritePin(GPIO_TypeDef *p, uint16_t n, GPIO_PinState s)
{ p->pin[n] = s; }

static inline void HAL_GPIO_TogglePin(GPIO_TypeDef *p, uint16_t n)
{ p->pin[n] = (p->pin[n] == GPIO_PIN_SET) ? GPIO_PIN_RESET : GPIO_PIN_SET; }

static inline int HAL_ADC_Start_DMA(ADC_HandleTypeDef *h, uint32_t *buf, uint32_t len)
{ (void)h; (void)buf; (void)len; return 0; }

/* UART çıktısı ekrana (stdout) yazılır */
static inline int HAL_UART_Transmit(UART_HandleTypeDef *h, uint8_t *data, uint16_t len, uint32_t timeout)
{ (void)h; (void)timeout; fwrite(data, 1, len, stdout); return 0; }

#endif /* STM32_HAL_MOCK_H */
