
#ifndef TI3_PROGRAMMENTWURF_SEGMENT_H
#define TI3_PROGRAMMENTWURF_SEGMENT_H
#include "adc.h"
#include "stm32g4xx_hal_adc_ex.h"
#include "tim.h"

static uint16_t r1;
static uint16_t r2;
static uint32_t avg_r1;
static uint32_t avg_r2;

void buffer_mean(const uint16_t *buffer, uint32_t *output);


static segment_init()
{

    /*
     * Calibrate ADCs + turn on DMA again
     */
    HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);
    HAL_ADC_Start_DMA(&hadc1, (uint16_t*)r1, 4U);
    HAL_ADCEx_Calibration_Start(&hadc2, ADC_SINGLE_ENDED);
    HAL_ADC_Start_DMA(&hadc2, (uint16_t*)r2, 4U);

    /*
     * We're on timer 6
     */
    HAL_TIM_Base_Start(&htim6);
}

static segment_cyclic()
{
    /*
     * Mean of the ADC values over the cyclic buffers r1 and r2
     */
    buffer_mean(r1, &avg_r1);
    buffer_mean(r2, &avg_r2);

    /*
     * Mapp the digit from the average value
     */
    uint32_t mapped_digit = (avg_r2*10)/4096;




}

#endif //TI3_PROGRAMMENTWURF_SEGMENT_H
