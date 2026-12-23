#ifndef HIGH_SCORE_H
#define HIGH_SCORE_H

#include <stdint.h>

void HighScore_Load(void);
void HighScore_Save(uint32_t score);
uint32_t HighScore_Get(void);

#endif
