#ifndef TI3_PROGRAMMENTWURF_SEGMENT_H
#define TI3_PROGRAMMENTWURF_SEGMENT_H
#include "stdint.h"
#define TIM3_COUNTER_CYCLES 8000U
#define TWELVE_BIT_MAX_VALUE 4095U



void buffer_mean(const uint16_t* buffer, uint32_t* output);
void digit_to_segment_cmd(uint32_t digit, uint32_t duty);
void segment_init();
void segment_cyclic();

#endif //TI3_PROGRAMMENTWURF_SEGMENT_H
