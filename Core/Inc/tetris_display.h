#ifndef TETRIS_DISPLAY_H
#define TETRIS_DISPLAY_H

#include "tetris_game.h"

void TetrisDisplay_TouchError(void);
void TetrisDisplay_Calibrate(int second);
void TetrisDisplay_Init(void);
void TetrisDisplay_Game(const TetrisState *state, const char *level);
void TetrisDisplay_SettledCells(const TetrisState *state);
void TetrisDisplay_Score(uint32_t score);
void TetrisDisplay_Piece(const Piece *piece);
void TetrisDisplay_Move(const Piece *previous, const Piece *next);
void TetrisDisplay_Preview(const TetrisState *state);
void TetrisDisplay_GameOver(const char *message);
void TetrisDisplay_Lobby(uint32_t high_score, const char *level, int selection);
void TetrisDisplay_LobbyOptions(const char *level, int selection);
void TetrisDisplay_Pause(uint32_t score, int selection);
void TetrisDisplay_PauseOptions(int selection);
void TetrisDisplay_Settings(int volume);
void TetrisDisplay_Volume(int volume);

#endif
