#ifndef TETRIS_APP_H
#define TETRIS_APP_H

#include "stm32f4xx_hal.h"

void TetrisApp_Init(RNG_HandleTypeDef *rng, TIM_HandleTypeDef *timer);
void TetrisApp_Update(void);

#endif
