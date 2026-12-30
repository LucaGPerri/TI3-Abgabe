#include "segment.h"

#include <stdbool.h>

#include "adc.h"
#include "stm32g4xx_hal_adc_ex.h"
#include "tim.h"
#define MAX_SEGMENT_INDEX 13


static uint16_t r1[4];
static uint16_t r2[4];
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
 *   6  1 1 0 1 1 1 1    0x6F
 *   7  0 1 1 1 1 0 0    0x3C
 *   8  1 1 1 1 1 1 1    0x7F
 *   9  1 1 1 1 1 0 1    0x7D
 *
 * @return
 */
static const uint8_t pattern_left[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x27, 0x7F, 0x6F};
static const uint8_t pattern_right[10] = {0x3F, 0x30, 0x5B, 0x79, 0x74, 0x6D, 0x6F, 0x3C, 0x7F, 0x7D};

static GPIO_TypeDef* segment_ports[7] = {
    SEG_A_GPIO_Port, SEG_B_GPIO_Port, SEG_C_GPIO_Port, SEG_D_GPIO_Port, SEG_E_GPIO_Port, SEG_F_GPIO_Port,
    SEG_G_GPIO_Port
};
static const uint16_t segment_pins[7] = {
    SEG_A_Pin, SEG_B_Pin, SEG_C_Pin, SEG_D_Pin, SEG_E_Pin, SEG_F_Pin, SEG_G_Pin
};

static uint8_t segment_index = 0;

void segment_init()
{
    /*
     * Calibrate ADCs + turn on DMA again
     */
    HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);
    HAL_ADC_Start_DMA(&hadc1, (uint32_t*)r1, 4);
    HAL_ADCEx_Calibration_Start(&hadc2, ADC_SINGLE_ENDED);
    HAL_ADC_Start_DMA(&hadc2, (uint32_t*)r2, 4);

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

void segment_cyclic()
{
    /*
     * Mean of the ADC values over the cyclic buffers r1 and r2
    */
    buffer_mean(r1, &avg_r1);
    buffer_mean(r2, &avg_r2);

    const uint32_t mapped_digit = (avg_r1 * 10) / 4096;
    const uint32_t duty = (((avg_r2 * avg_r2) / TWELVE_BIT_MAX_VALUE) * TIM3_COUNTER_PERIOD) / TWELVE_BIT_MAX_VALUE;
    digit_to_segment_cmd(mapped_digit, duty);
}

void buffer_mean(const uint16_t* buffer, uint32_t* output)
{
    uint32_t sum = 0;
    for (uint32_t i = 0; i < 4; i++)
    {
        sum += buffer[i];
    }

    *output = sum / 4;
}

void digit_to_segment_cmd(const uint32_t digit, const uint32_t duty)
{
    /* Turn off previous segment with respect to duty */
    GPIO_InitTypeDef prev_port = {0};
    prev_port.Pin = segment_pins[segment_index % 7];
    prev_port.Mode = GPIO_MODE_INPUT;
    if (duty < 10)
    {
        const uint8_t seg_pos_old = segment_index / 7; // left 0, right 1
        const uint32_t flickering_stuff = seg_pos_old == 0 ? GPIO_PULLUP : GPIO_NOPULL;
        /* fix lighting up at low duties */
        prev_port.Pull = segment_index % 7 == 0 ? flickering_stuff : GPIO_NOPULL;
    }
    else
    {
        prev_port.Pull = GPIO_NOPULL;
    }

    HAL_GPIO_Init(segment_ports[segment_index % 7], &prev_port);
    segment_index++;
    if (segment_index > 13) segment_index = 0;


    const uint32_t compare = segment_index / 7 == 0 ? duty : ((TIM3_COUNTER_PERIOD) - duty);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, compare);
    HAL_TIM_GenerateEvent(&htim3, TIM_EVENTSOURCE_UPDATE);

    const uint8_t segment_pos = segment_index / 7;
    const uint16_t pattern_l = pattern_left[digit];
    const uint16_t pattern_r = pattern_right[digit];
    const uint16_t active_pattern = segment_pos == 0 ? pattern_l : pattern_r;
    const bool is_on = (active_pattern & (1 << segment_index % 7)) > 0;


    if (is_on)
    {
        GPIO_InitTypeDef cur_port = {0};
        cur_port.Pin = segment_pins[segment_index % 7];
        cur_port.Mode = GPIO_MODE_OUTPUT_PP;
        cur_port.Pull = GPIO_NOPULL;
        const GPIO_PinState state = segment_pos == 0 ? GPIO_PIN_RESET : GPIO_PIN_SET;
        HAL_GPIO_WritePin(segment_ports[segment_index % 7], segment_pins[segment_index % 7], state);
        HAL_GPIO_Init(segment_ports[segment_index % 7], &cur_port);
    }
}
