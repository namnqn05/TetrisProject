#ifndef BUZZER_H
#define BUZZER_H

#include "stm32f4xx_hal.h"

enum { BUZZER_VOLUME_MAX = 5 };

typedef enum
{
  BUZZER_START,
  BUZZER_TAP,
  BUZZER_TURN,
  BUZZER_PAUSE,
  BUZZER_TEST,
  BUZZER_LOCK,
  BUZZER_CLEAR,
  BUZZER_VOLUME_SAMPLE,
  BUZZER_GAME_OVER
} BuzzerSound;

void Buzzer_Init(TIM_HandleTypeDef *timer);
void Buzzer_Stop(void);
void Buzzer_Play(BuzzerSound sound);
void Buzzer_Update(uint32_t now);
int Buzzer_IsPlaying(void);
int Buzzer_GetVolume(void);
void Buzzer_SetVolume(int level);

#endif
