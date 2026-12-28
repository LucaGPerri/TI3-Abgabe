#include "segment.h"

#include <stdbool.h>
#define MAX_SEGMENT_INDEX 13

void buffer_mean(const uint32_t* buffer, uint32_t* output)
{
    uint32_t sum = 0;
    for (uint32_t i = 0; i < 4; i++)
    {
        sum += buffer[i];
    }

    *output = sum / 4;
}

void digit_to_segment_cmd(const uint32_t digit)
{
    /* Turn off previous segment */
    GPIO_InitTypeDef prev_port = {0};
    prev_port.Pin = segment_pins[segment_index % 7];
    prev_port.Mode = GPIO_MODE_INPUT;
    prev_port.Pull = GPIO_NOPULL;
    segment_index++;
    if (segment_index > 13) segment_index = 0;


    const uint8_t segment_pos = segment_index / 7; // left 0, right 1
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
        HAL_GPIO_WritePin(segment_ports[segment_index], segment_pins[segment_index], state);
    }
    else
    {
        GPIO_InitTypeDef cur_port = {0};
        cur_port.Pin = segment_pins[segment_index % 7];
        cur_port.Mode = GPIO_MODE_INPUT;
        cur_port.Pull = GPIO_NOPULL;
    }
}
