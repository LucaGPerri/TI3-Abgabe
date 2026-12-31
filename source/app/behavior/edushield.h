/**
 * @file edushield.h
 * @brief Interface of the running light and button handling.
 */
#ifndef TI3_PROGRAMMENTWURF_EDUSHIELD_H
#define TI3_PROGRAMMENTWURF_EDUSHIELD_H
#define NUMBER_OF_LED_IN_RUNNING_LIGHT 5
#include <stdbool.h>

#include "main.h"


void edushield_cyclic();
void edushield_init();


#endif //TI3_PROGRAMMENTWURF_EDUSHIELD_H
