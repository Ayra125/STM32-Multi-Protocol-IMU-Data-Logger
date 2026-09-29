#ifndef STM32F4XX_HAL_H
#define STM32F4XX_HAL_H

#include <stdint.h>

typedef enum {
    HAL_OK = 0,
    HAL_ERROR = 1,
    HAL_BUSY = 2,
    HAL_TIMEOUT = 3
} HAL_StatusTypeDef;

typedef struct {
    uint32_t unused;
} SPI_HandleTypeDef;

typedef struct {
    uint32_t unused;
} GPIO_TypeDef;

typedef enum {
    GPIO_PIN_RESET = 0,
    GPIO_PIN_SET = 1
} GPIO_PinState;

extern GPIO_TypeDef mock_gpioa;
extern GPIO_TypeDef mock_gpiob;

#define GPIOA (&mock_gpioa)
#define GPIOB (&mock_gpiob)
#define GPIO_PIN_4 ((uint16_t)0x0010)
#define GPIO_PIN_6 ((uint16_t)0x0040)

HAL_StatusTypeDef HAL_SPI_Transmit(
    SPI_HandleTypeDef *hspi,
    const uint8_t *data,
    uint16_t size,
    uint32_t timeout);

HAL_StatusTypeDef HAL_SPI_Receive(
    SPI_HandleTypeDef *hspi,
    uint8_t *data,
    uint16_t size,
    uint32_t timeout);

void HAL_GPIO_WritePin(
    GPIO_TypeDef *port,
    uint16_t pin,
    GPIO_PinState state);

void HAL_Delay(uint32_t delay);
uint32_t HAL_GetTick(void);

#endif
