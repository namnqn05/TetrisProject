#include "buttons.h"
#include "main.h"

enum { BUTTON_DEBOUNCE_MS = 25 };

typedef struct
{
  GPIO_TypeDef *port;
  uint16_t pin;
  GPIO_PinState raw_level;
  GPIO_PinState stable_level;
  uint32_t changed_at;
} Button;

static Button left_button = {
  .port = GPIOE, .pin = GPIO_PIN_2, .raw_level = GPIO_PIN_SET, .stable_level = GPIO_PIN_SET
};
static Button right_button = {
  .port = GPIOE, .pin = GPIO_PIN_3, .raw_level = GPIO_PIN_SET, .stable_level = GPIO_PIN_SET
};
static Button rotate_button = {
  .port = GPIOE, .pin = GPIO_PIN_4, .raw_level = GPIO_PIN_SET, .stable_level = GPIO_PIN_SET
};
static Button drop_button = {
  .port = GPIOE, .pin = GPIO_PIN_5, .raw_level = GPIO_PIN_SET, .stable_level = GPIO_PIN_SET
};
static Button menu_button = {
  .port = GPIOD, .pin = GPIO_PIN_2, .raw_level = GPIO_PIN_SET, .stable_level = GPIO_PIN_SET
};

static int button_pressed(Button *button, uint32_t now)
{
  GPIO_PinState level = HAL_GPIO_ReadPin(button->port, button->pin);
  if (level != button->raw_level)
  {
    button->raw_level = level;
    button->changed_at = now;
  }

  if (level != button->stable_level && now - button->changed_at >= BUTTON_DEBOUNCE_MS)
  {
    button->stable_level = level;
    return level == GPIO_PIN_RESET;
  }

  return 0;
}

TetrisButtons Buttons_Read(uint32_t now)
{
  int left = button_pressed(&left_button, now);
  int right = button_pressed(&right_button, now);
  int select = button_pressed(&rotate_button, now);
  button_pressed(&drop_button, now);
  int back = button_pressed(&menu_button, now);

  return (TetrisButtons){
    .direction = right - left,
    .select = select,
    .back = back,
    .fast_drop = drop_button.stable_level == GPIO_PIN_RESET
  };
}
