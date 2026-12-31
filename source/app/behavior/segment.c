/**
 * @file segment.c
 * @brief ADC evaluation and multiplexing of the 7 segment displays.
 */
#include "segment.h"

#include <stdbool.h>

#include "adc.h"
#include "stm32g4xx_hal_adc_ex.h"
#include "tim.h"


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
 */
static const uint8_t pattern_left[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x27, 0x7F, 0x6F};
static const uint8_t pattern_right[10] = {0x3F, 0x30, 0x5B, 0x79, 0x74, 0x6D, 0x6F, 0x3C, 0x7F, 0x7D};

/* Array of all ports to simplify iteration */
static GPIO_TypeDef* segment_ports[7] = {
    SEG_A_GPIO_Port, SEG_B_GPIO_Port, SEG_C_GPIO_Port, SEG_D_GPIO_Port, SEG_E_GPIO_Port, SEG_F_GPIO_Port,
    SEG_G_GPIO_Port
};

/* Array of all pins (in the same order as their ports) to simplify iteration */
static const uint16_t segment_pins[7] = {
    SEG_A_Pin, SEG_B_Pin, SEG_C_Pin, SEG_D_Pin, SEG_E_Pin, SEG_F_Pin, SEG_G_Pin
};

/* Segments are lit in order. MAX 13 (7 left, 7 right) */
static uint8_t segment_index = 0;

static void buffer_mean(const uint16_t* buffer, uint32_t* output);
static void digit_to_segment_cmd(uint32_t digit, uint32_t duty);



/**
 * Initialize segment displays. This function first calibrates the ADCs R1 and R2,
 * then turns on the two timers (TIM3, TIM6) that are used for the segment displays.
 * Reset all GPIO Ports to Input and NOPULL (floating, so there is no leak current).
 *
 *  @brief Segment init.
 */
void segment_init()
{
    /*
     * Calibrate ADCs + turn on DMA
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

/**
 * Main function of the segment displays which is called every 1ms.
 * First calculate mean (REQ-SW8) then show on the two segment displays
 * using digit_to_segment_cmd().
 *
 * The duty is calculated quadratically (REQ-SW19).
 *
 *  @brief Main cyclic function
 */
void segment_cyclic()
{
    buffer_mean(r1, &avg_r1);
    buffer_mean(r2, &avg_r2);

    const uint32_t mapped_digit = (avg_r1 * 10) / 4096;
    const uint32_t duty = (((avg_r2 * avg_r2) / TWELVE_BIT_MAX_VALUE) * TIM3_COUNTER_CYCLES) / TWELVE_BIT_MAX_VALUE;
    digit_to_segment_cmd(mapped_digit, duty);
}

/**
 * Calculate the mean of all four values inside the ADC cyclic buffer per tick.
 * @param buffer Buffer of R1 or R2 (cyclic)
 * @param output Address to write the mean to.
 * @brief Mean of the buffer.
 */
static void buffer_mean(const uint16_t* buffer, uint32_t* output)
{
    uint32_t sum = 0;
    for (uint32_t i = 0; i < 4; i++)
    {
        sum += buffer[i];
    }
    *output = sum / 4;
}

/**
 * This function is responsible for showing the numbers on screen.
 * The 7 Segment display has two separate displays, one common anode
 * and one common cathode display.
 *
 * In compliance with REQ-SW18, this function makes use of the default 1ms
 * loop on main. The segments A-G of the segment displays are controlled serially,
 * where each previous segment gets turned off at the start of this function (Set to Input for
 * floating potential).
 *
 * The segment_index is then incremented (and wrapped if needed), and we calculate the segment
 * and display of the segment using the increased index. For segment_index <7, the left display
 * should be controlled and for segment_index >=7, the right display.
 *
 * We make use of the modulo operator to get the segment we reference
 * at this step and check if the segment needs to be turned on using
 * a bitmap on the corresponding digit pattern.
 *
 * The duty (set by ADC R2, REQ-SW19), must be inverted for the right display. Which display is
 * lit up can be controlled via the potential of the GPIO_pins (RESET for left, SET for right).
 *
 * Before we can set the pins for the digits, we need to correct for timing:
 * To prevent flickering (mostly at low duties), the compare value we calculate needs
 * to be updated immediately before we drive the next segment pin, since its preloaded
 * and would otherwise arrive late. To accomplish this, we make use of HAL_TIM_GenerateEvent.
 *
 * At low duties, segment A of the left display glowed due to a leak current. While the PWM signal is high,
 * current can flow through the displays to ground, lighting up segment A.
 * For the right display the pin is mostly high at low duty, so we pull it in
 * those slots to stop the leak. The other segment pins don't excert this behavior attached,
 * so they do not show this issue and stay at NOPULL.
 *
 * Finally we can configure the current GPIO port using the modulo operator again to pull the right ports and
 * pins from the arrays above.
 *
 * @param digit The digit to show
 * @param duty The currently active duty
 * @brief Convert digit to necessary segment GPIO commands.
 */
static void digit_to_segment_cmd(const uint32_t digit, const uint32_t duty)
{
    // turn off previous segment
    GPIO_InitTypeDef prev_port = {0};
    prev_port.Pin = segment_pins[segment_index % 7];
    prev_port.Mode = GPIO_MODE_INPUT;
    prev_port.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(segment_ports[segment_index % 7], &prev_port);

    segment_index++;
    if (segment_index > 13) segment_index = 0;

    const uint8_t segment_pos = segment_index / 7;
    const uint16_t pattern_l = pattern_left[digit];
    const uint16_t pattern_r = pattern_right[digit];
    const uint16_t active_pattern = segment_pos == 0 ? pattern_l : pattern_r;

    /*
     * The patterns start with SEG A at the LSB. We can shift by the segment_index to
     * arrive at the bit position of the current segment. If it's on, then the masked
     * value is not zero.
     */
    const bool is_on = (active_pattern & (1 << segment_index % 7)) > 0;

    uint32_t compare = 0;

    // invert duty for D2
    if (is_on)
    {
        compare = segment_pos == 0 ? duty : ((TIM3_COUNTER_CYCLES) - duty);

    }

    /*
     * Apply the change to the duty immediately and update the preloaded value
     * to prevent flickering.
     */
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, compare);
    HAL_TIM_GenerateEvent(&htim3, TIM_EVENTSOURCE_UPDATE);

    /*
     * We need to pull SEG_A for D2 to prevent
     * ghosting at low duties due to leak currents.
     */
    prev_port.Pin = SEG_A_Pin;
    prev_port.Pull = (is_on&&(segment_pos == 1)) ? GPIO_PULLUP : GPIO_NOPULL;
    HAL_GPIO_Init(SEG_A_GPIO_Port, &prev_port);

    if (is_on)
    {
        /*
         * Configure current segment port to OUTPUT
         * and set level according to display.
        */
        GPIO_InitTypeDef cur_port = {0};
        cur_port.Pin = segment_pins[segment_index % 7];
        cur_port.Mode = GPIO_MODE_OUTPUT_PP;
        cur_port.Pull = GPIO_NOPULL;
        const GPIO_PinState state = segment_pos == 0 ? GPIO_PIN_RESET : GPIO_PIN_SET;
        HAL_GPIO_WritePin(segment_ports[segment_index % 7], segment_pins[segment_index % 7], state);
        HAL_GPIO_Init(segment_ports[segment_index % 7], &cur_port);
    }

}
