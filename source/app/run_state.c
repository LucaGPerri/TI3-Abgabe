/**
 * @file      main_state.c
 * @author    Christian Hildenbrand
 * @date      01.05.2023
 *
 * @brief [description]
 */

/*******************************************************************************
* Includes
*******************************************************************************/

#include <stdbool.h>

#include "run_state.h"
#include "stm32g4xx_ll_tim.h"
#include "behavior/segment.h"
#include "./source/app/behavior/edushield.h"

/*******************************************************************************
* Defines
*******************************************************************************/

/*! Maximum Value of a 12-bit ADC channel */
#define UINT12_MAX_VALUE 0xFFFUL

/*! Conversion factor to obtain percent out of normalized value */
#define VALUE_TO_PERCENT 100UL

/*******************************************************************************
* Local Types and Typedefs
*******************************************************************************/

/*******************************************************************************
* Global Variables
*******************************************************************************/

/*******************************************************************************
* Static Function Prototypes
*******************************************************************************/

/*******************************************************************************
* Static Variables
*******************************************************************************/


static bool RunState_Cyclic_SelfTest(RunState const* pRunState, bool* pError)
{
    bool finished = false;

    DrvCrc_Cyclic(pRunState->pCfg->pDrvCrc);

    if (DrvCrc_GetState(pRunState->pCfg->pDrvCrc) == DrvCrcState_Finished)
    {
        if (DrvCrc_IsValid(pRunState->pCfg->pDrvCrc) != false)
        {
            /* Nothing to do */
        }
        else
        {
            /* Nothing to do */
        }

        finished = true;
    }

    return finished;
}


static void RunState_Cyclic_Running(RunState* const pRunState)
{
    if (sw1_pressed)
    {
        HAL_GPIO_WritePin(LED_D0_GPIO_Port, LED_D0_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(LED_D1_GPIO_Port, LED_D1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(LED_D2_GPIO_Port, LED_D2_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(LED_D3_GPIO_Port, LED_D3_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(LED_D4_GPIO_Port, LED_D4_Pin, GPIO_PIN_RESET);
        led_position = 0; //start D0
        dT = 0;
        return;
    }
    if (HAL_GetTick() - last_sw2_tick >= 50)
    {
        last_sw2_tick = HAL_GetTick();
        const GPIO_PinState sw2_pol = HAL_GPIO_ReadPin(BTN_SW2_GPIO_Port, BTN_SW2_Pin);
        if (sw2_last == GPIO_PIN_SET && sw2_pol == GPIO_PIN_RESET)
        {
            update_speed(&sw2);
        }
        sw2_last = sw2_pol;
    }

    edushield_cyclic();
    segment_cyclic();
}

static void RunState_Cyclic_Error(RunState const* pRunState)
{
    assert_param(0);
}

/*******************************************************************************
* Functions
*******************************************************************************/

void RunState_Construct(RunState* const pThis, RunStateConfig const* const pCfg)
{
    assert_param(pThis != NULL);
    assert_param(pThis->constructed == false);
    assert_param(pCfg != NULL);

    pThis->pCfg = pCfg;

    pThis->initialized = false;
    pThis->constructed = true;
}

void RunState_Init(RunState* const pThis)
{
    assert_param(pThis != NULL);
    assert_param(pThis->initialized == false);
    assert_param(pThis->constructed == true);

    /* Initialize the modules */
    DrvCrc_Init(pThis->pCfg->pDrvCrc);

    pThis->data.state = RunState_SelfTest;

    pThis->initialized = true;
}

void RunState_Cyclic(RunState* const pThis)
{
    assert_param(pThis != NULL);
    assert_param(pThis->constructed == true);
    assert_param(pThis->initialized == true);

    pThis->data.cycleCounter++;

    if (pThis->data.state == RunState_SelfTest)
    {
        bool error = false;

        if (RunState_Cyclic_SelfTest(pThis, &error))
        {
            if (error == true)
            {
                pThis->data.state = RunState_Error;
            }

            else
            {
                pThis->data.state = RunState_Running;
            }
        }
    }

    else if (pThis->data.state == RunState_Running)
    {
        RunState_Cyclic_Running(pThis);
    }

    else
    {
        RunState_Cyclic_Error(pThis);
    }
}
