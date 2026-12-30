#include "edushield.h"
#include "main.h"
#include "stm32g4xx_hal.h"
#include "rtc.h"
#include "stm32g4xx_hal_gpio.h"

/* LED Runlight configs  */
static uint8_t sw2 = 8;
static GPIO_PinState sw2_last = GPIO_PIN_SET;
static GPIO_PinState b1_last = GPIO_PIN_RESET;
static volatile bool sw1_pressed = false;

/* LED Runlight Position Variables*/
static uint32_t led_last = 0;
static uint32_t dT = 0;
static uint8_t led_position = 0;

/* SW 1 debounce */
static uint32_t last_sw1_tick = 0;

/* SW 2 debounce */
static uint32_t last_sw2_tick = 0;

/* B1 User Button Guards */
static uint32_t last_b1_tick = 0;
static bool b1_is_armed = false;
static bool b1_is_pressed = false;


/**
 * Small helper function for cycling the speed. sw2_mode starts at 8 (speeds are multiples of 125ms)
 * and is then halved every button press until the lowest possible value is reached,
 * where it is reset to the highest power factor.
 * @param sw2_mode
 *
 *  @brief Cycle the delay speed of the running light.
 */
void update_speed(uint8_t* sw2_mode)
{
    if (*sw2_mode == 1)
    {
        *sw2_mode = 8;
    }
    else
    {
        *sw2_mode /= 2;
    }
}

/**
 * Switches the running lights on the edushield. All lights are turned off and
 * the next light in the position is turned on. This is fine (REQ-SW4) because the switch
 * off is faster than the human eye can see.
 * @param pos The position to turn on
 *
 *  @brief Move running light to next LED.
 */
void led_move(const int pos)
{
    HAL_GPIO_WritePin(LED_D0_GPIO_Port, LED_D0_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_D1_GPIO_Port, LED_D1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_D2_GPIO_Port, LED_D2_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_D3_GPIO_Port, LED_D3_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_D4_GPIO_Port, LED_D4_Pin, GPIO_PIN_RESET);

    if (pos == 0)
    {
        HAL_GPIO_WritePin(LED_D0_GPIO_Port, LED_D0_Pin, GPIO_PIN_SET);
    }
    if (pos == 1)
    {
        HAL_GPIO_WritePin(LED_D1_GPIO_Port, LED_D1_Pin, GPIO_PIN_SET);
    }
    if (pos == 2)
    {
        HAL_GPIO_WritePin(LED_D2_GPIO_Port, LED_D2_Pin, GPIO_PIN_SET);
    }
    if (pos == 3)
    {
        HAL_GPIO_WritePin(LED_D3_GPIO_Port, LED_D3_Pin, GPIO_PIN_SET);
    }
    if (pos == 4)
    {
        HAL_GPIO_WritePin(LED_D4_GPIO_Port, LED_D4_Pin, GPIO_PIN_SET);
    }
};

/**
 * Handles all button presses on the edushield, including:
 *
 * SW2 pressed, edge detection with debounce (REQ-SW6)
 * SW1 pressed (set by the EXIT handler) (REQ-SW5)
 * USER Button B1 pressed, debounced and guarded
 *
 * The sleep/wakeup behavior is also defined here (REQ-SW26 - REQ-SW28)
 * @return false, when sw1 has been pressed and the lights are to be turned off
 *
 * @brief Handle button presses on the edushield.
 */
bool check_btn_presses()
{
    const uint32_t cur_tick = HAL_GetTick();

    /*
     * Debounce SW2 and update speed after falling edge.
     */
    if (cur_tick - last_sw2_tick >= 50)
    {
        last_sw2_tick = cur_tick;
        const GPIO_PinState sw2_pol = HAL_GPIO_ReadPin(BTN_SW2_GPIO_Port, BTN_SW2_Pin);
        if (sw2_last == GPIO_PIN_SET && sw2_pol == GPIO_PIN_RESET)
        {
            update_speed(&sw2);
        }
        sw2_last = sw2_pol;
    }

    if (cur_tick - last_b1_tick >= 50)
    {
        last_b1_tick = cur_tick;
        const GPIO_PinState b1_pol = HAL_GPIO_ReadPin(BTN_B1_GPIO_Port, BTN_B1_Pin);
        /*
         * Guard B1 at wakeup press, if pressed while awake enter shutdown mode
         */
        if (b1_pol == GPIO_PIN_SET)
        {
            b1_is_pressed = b1_is_armed;
        }else if (b1_is_pressed)
        {
            HAL_RTCEx_DeactivateWakeUpTimer(&hrtc);
            __HAL_RTC_WAKEUPTIMER_CLEAR_FLAG(&hrtc, RTC_FLAG_WUTF);
            HAL_RTCEx_SetWakeUpTimer_IT(&hrtc, 59, RTC_WAKEUPCLOCK_CK_SPRE_16BITS);

            HAL_PWR_DisableWakeUpPin(PWR_WAKEUP_PIN2);
            __HAL_PWR_CLEAR_FLAG(PWR_FLAG_WU);
            HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN2);

            b1_is_armed = false;
            /* Go to sleep */
            HAL_PWREx_EnterSHUTDOWNMode();
        }else
        {
            b1_is_armed = true;
        }
    }

    /*
     * When SW1 was toggled, turn light of if on. Update dT.
     */
    if (sw1_pressed)
    {
        HAL_GPIO_WritePin(LED_D0_GPIO_Port, LED_D0_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(LED_D1_GPIO_Port, LED_D1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(LED_D2_GPIO_Port, LED_D2_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(LED_D3_GPIO_Port, LED_D3_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(LED_D4_GPIO_Port, LED_D4_Pin, GPIO_PIN_RESET);
        led_position = 0; //start D0
        dT = 0; // theoretically worse power profile than just setting it to 1000
        return false;
    }
    return true;
}

/**
 * Cyclic function for all edushield features. This function essentially
 * just wraps check_btn_presses() and led_move() and checks if the current tick
 * is of interest to us (delay between switching lights) for calling them.
 *
 * @brief Cylic function for edushield
 */
void edushield_cyclic()
{
    if (!check_btn_presses()) return; // return early because sw1 was pressed
    if (HAL_GetTick() - led_last >= dT)
    {
        led_last = HAL_GetTick();
        dT = 125 * sw2;
        led_move(led_position);
        led_position = (led_position + 1) % NUMBER_OF_LED_IN_RUNNING_LIGHT;
    }
    return;
};

/**
 * Initialization Function for edushield features.
 *
 * @brief Init edushield.
 */
void edushield_init()
{
    HAL_GPIO_WritePin(LED_D0_GPIO_Port, LED_D0_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_D1_GPIO_Port, LED_D1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_D2_GPIO_Port, LED_D2_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_D3_GPIO_Port, LED_D3_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_D4_GPIO_Port, LED_D4_Pin, GPIO_PIN_RESET);
};

/**
 * External Interrupt Callback for SW1, SW1 is additionally debounced here.
 * @param GPIO_Pin Pin of the button that caused the interrupt
 * @brief Interrupthandler for SW1
 */
void HAL_GPIO_EXTI_Callback(const uint16_t GPIO_Pin)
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
