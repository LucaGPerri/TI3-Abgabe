#ifndef TI3_PROGRAMMENTWURF_EDUSHIELD_H
#define TI3_PROGRAMMENTWURF_EDUSHIELD_H
#define NUMBER_OF_LED_IN_RUNNING_LIGHT 5UL
#include <stdbool.h>

#include "main.h"
#include "stm32g4xx_hal_gpio.h"


/* LED Runlight configs  */
static uint8_t sw2 = 8;
static GPIO_PinState sw2_last = GPIO_PIN_SET;
static volatile bool sw1_pressed = false;

/* LED Runlight Position Variables*/
static uint32_t led_last = 0;
static uint32_t dT = 0;
static uint8_t led_position = 0;

/* SW 1 debounce */
static uint32_t last_sw1_tick = 0;

/* SW 2 debounce */
static uint32_t last_sw2_tick = 0;

static inline void led_move(const int pos)
{
    HAL_GPIO_WritePin(LED_D0_GPIO_Port, LED_D0_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_D1_GPIO_Port, LED_D1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_D2_GPIO_Port, LED_D2_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_D3_GPIO_Port, LED_D3_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_D4_GPIO_Port, LED_D4_Pin, GPIO_PIN_RESET);

    if (pos == 0)
    {
        HAL_GPIO_WritePin(LED_D0_GPIO_Port, LED_D0_Pin, GPIO_PIN_SET);
    }
    if (pos == 1)
    {
        HAL_GPIO_WritePin(LED_D1_GPIO_Port, LED_D1_Pin, GPIO_PIN_SET);
    }
    if (pos == 2)
    {
        HAL_GPIO_WritePin(LED_D2_GPIO_Port, LED_D2_Pin, GPIO_PIN_SET);
    }
    if (pos == 3)
    {
        HAL_GPIO_WritePin(LED_D3_GPIO_Port, LED_D3_Pin, GPIO_PIN_SET);
    }
    if (pos == 4)
    {
        HAL_GPIO_WritePin(LED_D4_GPIO_Port, LED_D4_Pin, GPIO_PIN_SET);
    }
};

static inline bool edushield_cyclic()
{
    if (HAL_GetTick() - led_last >= dT)
    {
        led_last = HAL_GetTick();
        dT = 125 * sw2;
        led_move(led_position);
        led_position = (led_position + 1) % NUMBER_OF_LED_IN_RUNNING_LIGHT;
    }
    return false;
};

static inline void update_speed(uint8_t* sw2_mode)
{
    if (*sw2_mode == 1)
    {
        *sw2_mode = 8;
    }
    else
    {
        *sw2_mode /= 2;
    }
};

static inline void edushield_init()
{
    HAL_GPIO_WritePin(LED_D0_GPIO_Port, LED_D0_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_D1_GPIO_Port, LED_D1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_D2_GPIO_Port, LED_D2_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_D3_GPIO_Port, LED_D3_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_D4_GPIO_Port, LED_D4_Pin, GPIO_PIN_RESET);
};


#endif //TI3_PROGRAMMENTWURF_EDUSHIELD_H
