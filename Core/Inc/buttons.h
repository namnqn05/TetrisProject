#ifndef BUTTONS_H
#define BUTTONS_H

#include <stdint.h>

typedef struct
{
  int direction;
  int select;
  int back;
  int fast_drop;
} TetrisButtons;

TetrisButtons Buttons_Read(uint32_t now);

#endif
