#include "edushield.h"
#include "main.h"
#include "stm32g4xx_hal.h"

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == BTN_SW1_Pin)
    {
        const uint32_t cur_tick = HAL_GetTick();
        if (cur_tick - last_sw1_tick > 50)
        {
            sw1_pressed = !sw1_pressed;
        }
        last_sw1_tick = cur_tick;
    }
}
