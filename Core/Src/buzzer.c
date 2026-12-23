#include "buzzer.h"
#include "main.h"

typedef struct
{
  uint16_t duration_ms;
  uint8_t on;
} BuzzerStep;

/* MH-FMD generates its own pitch. TIM2 gates its active-low input at 100 Hz. */
static const BuzzerStep start_sound[] = {{90, 1}, {50, 0}, {160, 1}, {0, 0}};
static const BuzzerStep tap_sound[] = {{80, 1}, {0, 0}};
static const BuzzerStep turn_sound[] = {{60, 1}, {40, 0}, {80, 1}, {0, 0}};
static const BuzzerStep pause_sound[] = {{150, 1}, {0, 0}};
static const BuzzerStep test_sound[] = {{350, 1}, {120, 0}, {350, 1}, {0, 0}};
static const BuzzerStep lock_sound[] = {{55, 1}, {0, 0}};
static const BuzzerStep clear_sound[] = {{110, 1}, {60, 0}, {180, 1}, {0, 0}};
static const BuzzerStep volume_sample[] = {{280, 1}, {0, 0}};
static const BuzzerStep game_over_sound[] = {
  {110, 1}, {50, 0}, {110, 1}, {50, 0}, {240, 1}, {0, 0}
};

static const BuzzerStep *step;
static uint32_t started_at;
static uint32_t period;
static TIM_HandleTypeDef *buzzer_timer;
static int volume = BUZZER_VOLUME_MAX;

static void set_output(int on)
{
  static const uint8_t active_percent[] = {0, 20, 35, 55, 75, 100};
  uint32_t low_ticks = on ? period * active_percent[volume] / 100U : 0U;
  // PWM1 with low polarity outputs high for CCR=0, including between sounds.
  __HAL_TIM_SET_COMPARE(buzzer_timer, TIM_CHANNEL_1, low_ticks);
  buzzer_timer->Instance->EGR = TIM_EGR_UG;
}

void Buzzer_Init(TIM_HandleTypeDef *timer)
{
  buzzer_timer = timer;
  __HAL_RCC_GPIOA_CLK_ENABLE();
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);

  GPIO_InitTypeDef pin = {0};
  pin.Pin = GPIO_PIN_5;
  pin.Mode = GPIO_MODE_OUTPUT_PP;
  pin.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &pin);

  uint32_t timer_clock = HAL_RCC_GetPCLK1Freq();
  // With TIMPRE at reset, a divided APB1 doubles the timer clock.
  if ((RCC->CFGR & RCC_CFGR_PPRE1) != RCC_CFGR_PPRE1_DIV1)
    timer_clock *= 2U;
  period = timer_clock / (timer->Init.Prescaler + 1U) / 100U;
  __HAL_TIM_SET_AUTORELOAD(timer, period - 1U);
  set_output(0);

  if (HAL_TIM_PWM_Start(timer, TIM_CHANNEL_1) != HAL_OK)
    Error_Handler();

  // Connect the timer only after its output is configured to idle high.
  pin.Mode = GPIO_MODE_AF_PP;
  pin.Alternate = GPIO_AF1_TIM2;
  HAL_GPIO_Init(GPIOA, &pin);
}

void Buzzer_Stop(void)
{
  step = NULL;
  set_output(0);
}

void Buzzer_Play(BuzzerSound sound)
{
  static const BuzzerStep *const sounds[] = {
    [BUZZER_START] = start_sound,
    [BUZZER_TAP] = tap_sound,
    [BUZZER_TURN] = turn_sound,
    [BUZZER_PAUSE] = pause_sound,
    [BUZZER_TEST] = test_sound,
    [BUZZER_LOCK] = lock_sound,
    [BUZZER_CLEAR] = clear_sound,
    [BUZZER_VOLUME_SAMPLE] = volume_sample,
    [BUZZER_GAME_OVER] = game_over_sound
  };
  if (!volume)
  {
    Buzzer_Stop();
    return;
  }
  step = sounds[sound];
  started_at = HAL_GetTick();
  set_output(step->on);
}

void Buzzer_Update(uint32_t now)
{
  while (step && now - started_at >= step->duration_ms)
  {
    started_at += step->duration_ms;
    ++step;
    if (!step->duration_ms)
    {
      Buzzer_Stop();
      return;
    }
    set_output(step->on);
  }
}

int Buzzer_IsPlaying(void)
{
  return step != NULL;
}

int Buzzer_GetVolume(void)
{
  return volume;
}

void Buzzer_SetVolume(int level)
{
  if (level < 0 || level > BUZZER_VOLUME_MAX) return;
  volume = level;
  if (!volume) Buzzer_Stop();
  else if (step) set_output(step->on);
}
