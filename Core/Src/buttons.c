#include "buttons.h"
#include "stm32f429i_discovery_ts.h"

static Touch contact;
static uint32_t sampled_at, seen_at;
static int raw_x, raw_y;
static int x0, y0, dx, dy;

// Use the raw ADC values so either direction of the Y axis is supported.
int Touch_Calibrate(int second)
{
  static int first_x, first_y;
  if (!second)
  {
    first_x = raw_x;
    first_y = raw_y;
    return 1;
  }
  int span_x = raw_x - first_x, span_y = raw_y - first_y;
  if ((span_x > -1500 && span_x < 1500) || (span_y > -1500 && span_y < 1500))
    return 0;
  x0 = first_x;
  y0 = first_y;
  dx = span_x;
  dy = span_y;
  return 1;
}

static int map_axis(int raw, int start, int span, int low, int high, int size)
{
  int pixel = low + (raw - start) * (high - low) / span;
  if (pixel < 0) return 0;
  return pixel >= size ? size - 1 : pixel;
}

int Touch_Init(void)
{
  return BSP_TS_Init(240, 320) == TS_OK;
}

Touch Touch_Read(uint32_t now)
{
  contact.pressed = 0;
  if (now - sampled_at >= 12)
  {
    sampled_at = now;
    TS_StateTypeDef state = {0};
    BSP_TS_GetState(&state);
    if (state.TouchDetected)
    {
      raw_x = state.RawX;
      raw_y = state.RawY;
      if (dx && dy)
      {
        state.X = map_axis(raw_x, x0, dx, CAL_LEFT, CAL_RIGHT, 240);
        state.Y = map_axis(raw_y, y0, dy, CAL_TOP, CAL_BOTTOM, 320);
      }
      // Capture the original target until release, even across screen changes.
      if (!contact.held)
      {
        contact.x = state.X;
        contact.y = state.Y;
        contact.pressed = contact.held = 1;
      }
      seen_at = now;
    }
    else if (now - seen_at >= 45)
      contact.held = 0;
  }
  return contact;
}
