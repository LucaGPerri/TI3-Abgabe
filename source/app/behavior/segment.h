/**
 * @file segment.h
 * @brief Interface of the 7 segment displays.
 */
#ifndef TI3_PROGRAMMENTWURF_SEGMENT_H
#define TI3_PROGRAMMENTWURF_SEGMENT_H
#include "stdint.h"
#define TIM3_COUNTER_CYCLES 8000U
#define TWELVE_BIT_MAX_VALUE 4095U


void segment_init();
void segment_cyclic();

#endif //TI3_PROGRAMMENTWURF_SEGMENT_H
