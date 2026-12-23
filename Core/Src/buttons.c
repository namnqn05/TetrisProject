#include "buttons.h"
#include "stm32f429i_discovery.h"

enum { DEBOUNCE_MS = 20 };
static uint32_t candidate, stable, changed_at[5];

void Buttons_Init(void)
{
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  GPIO_InitTypeDef pins = {0};
  pins.Pin = GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5;
  pins.Mode = GPIO_MODE_INPUT;
  pins.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOE, &pins);
  pins.Pin = GPIO_PIN_2;
  HAL_GPIO_Init(GPIOD, &pins);
  BSP_PB_Init(BUTTON_KEY, BUTTON_MODE_GPIO);
  candidate = stable = 0;
}

Buttons Buttons_Read(uint32_t now)
{
  // External buttons are active low. The onboard USER button is active high.
  uint32_t raw = (~GPIOE->IDR >> 2) & 0x0Fu;
  if (HAL_GPIO_ReadPin(GPIOD, GPIO_PIN_2) == GPIO_PIN_RESET ||
      BSP_PB_GetState(BUTTON_KEY))
    raw |= BTN_USER;
  uint32_t previous = stable;
  for (unsigned i = 0; i < 5; ++i)
  {
    uint32_t bit = 1u << i;
    if ((raw ^ candidate) & bit)
    {
      candidate ^= bit;
      changed_at[i] = now;
    }
    else if (((candidate ^ stable) & bit) && now - changed_at[i] >= DEBOUNCE_MS)
      stable ^= bit;
  }
  return (Buttons){stable & ~previous, stable};
}
