#ifndef TI3_PROGRAMMENTWURF_SEGMENT_H
#define TI3_PROGRAMMENTWURF_SEGMENT_H
#include "adc.h"
#include "stm32g4xx_hal_adc_ex.h"
#include "tim.h"
#define TIM3_COUNTER_PERIOD 7999U
#define TWELVE_BIT_MAX_VALUE 4096U



void buffer_mean(const uint16_t* buffer, uint32_t* output);
void digit_to_segment_cmd(uint32_t digit);
void segment_init();
void segment_cyclic();

#endif //TI3_PROGRAMMENTWURF_SEGMENT_H
