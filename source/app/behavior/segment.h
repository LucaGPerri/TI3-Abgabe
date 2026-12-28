
#ifndef TI3_PROGRAMMENTWURF_SEGMENT_H
#define TI3_PROGRAMMENTWURF_SEGMENT_H
#include "adc.h"
#include "stm32g4xx_hal_adc_ex.h"
#include "tim.h"
#define TIM3_COUNTER_PERIOD 7999U
#define TWELVE_BIT_MAX_VALUE 4096U

static uint16_t r1;
static uint16_t r2;
static uint32_t avg_r1;
static uint32_t avg_r2;

/**
 * Patterns left
 *
 *      g f e d c b a
 *   0  0 1 1 1 1 1 1    0x3F
 *   1  0 0 0 0 1 1 0    0x06
 *   2  1 0 1 1 0 1 1    0x5B
 *   3  1 0 0 1 1 1 1    0x4F
 *   4  1 1 0 0 1 1 0    0x66
 *   5  1 1 0 1 1 0 1    0x6D
 *   6  1 1 1 1 1 0 1    0x7D
 *   7  0 1 0 0 1 1 1    0x27
 *   8  1 1 1 1 1 1 1    0x7F
 *   9  1 1 0 1 1 1 1    0x6F
 *
 * Patterns right
 *
 *      g f e d c b a
 *   0  0 1 1 1 1 1 1    0x3F
 *   1  0 1 1 0 0 0 0    0x30
 *   2  1 0 1 1 0 1 1    0x5B
 *   3  1 1 1 1 0 0 1    0x79
 *   4  1 1 1 0 1 0 0    0x74
 *   5  1 1 0 1 1 0 1    0x6D
 *   6  1 1 1 1 0 1 1    0x7B
 *   7  0 1 1 1 1 0 0    0x3C
 *   8  1 1 1 1 1 1 1    0x7F
 *   9  1 1 1 1 1 0 1    0x7D
 *
 * @return
 */
static constexpr uint8_t pattern_left[10]{0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x27, 0x7F, 0x6F};
static constexpr uint8_t pattern_right[10]{0x3F, 0x30, 0x5B, 0x79, 0x74, 0x6D, 0x7B, 0x3C, 0x7F, 0x7D};

static GPIO_TypeDef* segment_ports[7]{SEG_A_GPIO_Port, SEG_B_GPIO_Port, SEG_C_GPIO_Port, SEG_D_GPIO_Port, SEG_E_GPIO_Port, SEG_F_GPIO_Port, SEG_G_GPIO_Port};
static constexpr uint16_t segment_pins[7] = {
    SEG_A_Pin, SEG_B_Pin, SEG_C_Pin, SEG_D_Pin, SEG_E_Pin, SEG_F_Pin, SEG_G_Pin
};

static uint8_t segment_index = 0;


void buffer_mean(const uint16_t *buffer, uint32_t *output);
void digit_to_segment_cmd(const uint32_t digit);

static void segment_init()
{

    /*
     * Calibrate ADCs + turn on DMA again
     */
    HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);
    HAL_ADC_Start_DMA(&hadc1, (uint16_t*)r1, 4U);
    HAL_ADCEx_Calibration_Start(&hadc2, ADC_SINGLE_ENDED);
    HAL_ADC_Start_DMA(&hadc2, (uint16_t*)r2, 4U);

    /*
     * We're on timer 6, PWM is on timer 3 CH3
     */
    HAL_TIM_Base_Start(&htim6);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);
    GPIO_InitTypeDef init_port = {0};
    init_port.Mode = GPIO_MODE_INPUT;
    init_port.Pull = GPIO_NOPULL;

    for (int i = 0; i < 7; i++)
    {

        init_port.Pin = segment_pins[i];
        HAL_GPIO_Init(segment_ports[i], &init_port);
    }

}

static void segment_cyclic()
{
    /*
     * Mean of the ADC values over the cyclic buffers r1 and r2
     */
    buffer_mean(r1, &avg_r1);
    buffer_mean(r2, &avg_r2);

    const uint32_t mapped_digit = (avg_r1*10)/4096;
    digit_to_segment_cmd(mapped_digit);

    const uint32_t duty = (((avg_r2*avg_r2)/TWELVE_BIT_MAX_VALUE)*TIM3_COUNTER_PERIOD)/TWELVE_BIT_MAX_VALUE;
    const uint32_t compare = segment_index/7 == 0?duty:((TIM3_COUNTER_PERIOD+1)-duty);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, compare);

}

#endif //TI3_PROGRAMMENTWURF_SEGMENT_H
