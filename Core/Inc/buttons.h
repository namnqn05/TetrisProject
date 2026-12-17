#ifndef BUTTONS_H
#define BUTTONS_H
#include <stdint.h>

typedef struct
{
  int x, y;
  int pressed, held;
} Touch;

int Touch_Init(void);
enum { CAL_LEFT = 30, CAL_TOP = 40, CAL_RIGHT = 210, CAL_BOTTOM = 280 };
int Touch_Calibrate(int second);
Touch Touch_Read(uint32_t now);
#endif
