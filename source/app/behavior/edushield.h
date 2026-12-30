#ifndef TI3_PROGRAMMENTWURF_EDUSHIELD_H
#define TI3_PROGRAMMENTWURF_EDUSHIELD_H
#define NUMBER_OF_LED_IN_RUNNING_LIGHT 5UL
#include <stdbool.h>

#include "main.h"

void update_speed(uint8_t* sw2_mode);
void led_move(const int pos);
bool check_btn_presses();

void edushield_cyclic();
void edushield_init();


#endif //TI3_PROGRAMMENTWURF_EDUSHIELD_H
