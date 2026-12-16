#include "buzzer.h"
#include "main.h"

typedef struct
{
  uint16_t frequency_hz;
  uint16_t duration_ms;
} BuzzerNote;

/* A zero frequency is a rest. A zero duration ends the sound. */
static const BuzzerNote lock_sound[] = {{1400, 55}, {0, 0}};
static const BuzzerNote clear_sound[] = {{1600, 70}, {0, 35}, {2200, 100}, {0, 0}};
static const BuzzerNote volume_sample[] = {{1100, 110}, {0, 0}};
static const BuzzerNote game_over_sound[] = {
  {1400, 110}, {0, 30}, {1000, 110}, {0, 30}, {650, 170}, {0, 0}
};
static const BuzzerNote *buzzer_note;
static uint32_t note_started_at;
static uint32_t buzzer_counter_hz;
static TIM_HandleTypeDef *buzzer_timer;
static int volume = BUZZER_VOLUME_MAX;

static void set_buzzer_frequency(uint16_t frequency_hz)
{
  uint32_t duty = 0;
  if (frequency_hz != 0 && volume > 0)
  {
    uint32_t period = buzzer_counter_hz / frequency_hz;
    __HAL_TIM_SET_AUTORELOAD(buzzer_timer, period - 1U);
    duty = period * (uint32_t)volume / (2U * BUZZER_VOLUME_MAX);
  }
  __HAL_TIM_SET_COMPARE(buzzer_timer, TIM_CHANNEL_1, duty);
  /* Load the buffered compare value and begin the new period immediately. */
  buzzer_timer->Instance->EGR = TIM_EGR_UG;
}

void Buzzer_Init(TIM_HandleTypeDef *timer)
{
  buzzer_timer = timer;
  uint32_t timer_clock = HAL_RCC_GetPCLK1Freq();
  /* With TIMPRE at its reset setting, a divided APB1 doubles the timer clock. */
  if ((RCC->CFGR & RCC_CFGR_PPRE1) != RCC_CFGR_PPRE1_DIV1)
  {
    timer_clock *= 2U;
  }
  buzzer_counter_hz = timer_clock / (buzzer_timer->Init.Prescaler + 1U);

  if (HAL_TIM_PWM_Start(buzzer_timer, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
}

void Buzzer_Stop(void)
{
  buzzer_note = NULL;
  set_buzzer_frequency(0);
}

void Buzzer_Play(BuzzerSound sound)
{
  static const BuzzerNote *const sounds[] = {
    [BUZZER_LOCK] = lock_sound,
    [BUZZER_CLEAR] = clear_sound,
    [BUZZER_VOLUME_SAMPLE] = volume_sample,
    [BUZZER_GAME_OVER] = game_over_sound
  };
  buzzer_note = sounds[sound];
  note_started_at = HAL_GetTick();
  set_buzzer_frequency(buzzer_note->frequency_hz);
}

void Buzzer_Update(uint32_t now)
{
  if (buzzer_note == NULL || now - note_started_at < buzzer_note->duration_ms)
  {
    return;
  }

  ++buzzer_note;
  if (buzzer_note->duration_ms == 0)
  {
    Buzzer_Stop();
    return;
  }

  note_started_at = now;
  set_buzzer_frequency(buzzer_note->frequency_hz);
}

int Buzzer_IsPlaying(void)
{
  return buzzer_note != NULL;
}

int Buzzer_GetVolume(void)
{
  return volume;
}

void Buzzer_SetVolume(int level)
{
  volume = level;
}
