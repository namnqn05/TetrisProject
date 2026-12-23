#ifndef BUTTONS_H
#define BUTTONS_H
#include <stdint.h>

enum {
  BTN_LEFT = 1, BTN_RIGHT = 2, BTN_TURN = 4, BTN_DROP = 8, BTN_USER = 16
};
typedef struct {
  uint32_t pressed, held;
} Buttons;

void Buttons_Init(void);
Buttons Buttons_Read(uint32_t now);
#endif
