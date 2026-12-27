//
// Created by luca- on 12/27/2026.
//

#include "segment.h"

void buffer_mean(const uint16_t* buffer, uint32_t* output)
{
    uint32_t sum = 0;
    for (uint16_t i = 0; i < 4; i++)
    {
        sum += buffer[i];
    }

    *output = sum/4;
}
