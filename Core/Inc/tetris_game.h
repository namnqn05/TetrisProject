#ifndef TETRIS_GAME_H
#define TETRIS_GAME_H

#include <stdint.h>
enum
{
  PIECE_O,
  PIECE_I,
  PIECE_T,
  PIECE_S,
  PIECE_Z,
  PIECE_J,
  PIECE_L,
  PIECE_TYPE_COUNT,
  PIECE_CELL_COUNT = 4
};
enum { BOARD_COLS = 10, BOARD_ROWS = 20, PREVIEW_COUNT = 3 };

typedef struct
{
  int col;
  int row;
} Cell;

typedef struct
{
  Cell origin;
  Cell offsets[PIECE_CELL_COUNT];
  uint8_t type;
} Piece;

typedef struct
{
  /* Zero is empty. Occupied cells store the piece type plus one. */
  uint8_t settled_cells[BOARD_ROWS][BOARD_COLS];
  Piece active_piece;
  uint8_t upcoming_pieces[PREVIEW_COUNT + 1];
  uint32_t score;
} TetrisState;

typedef enum
{
  TETRIS_SPAWN_OK,
  TETRIS_SPAWN_BLOCKED,
  TETRIS_SPAWN_RNG_ERROR
} TetrisSpawnResult;

typedef int (*TetrisRandomSample)(uint32_t *sample);

void TetrisGame_Reset(TetrisRandomSample random_sample);
const TetrisState *TetrisGame_State(void);
const Cell *TetrisGame_ShapeOffsets(uint8_t type);
Cell TetrisGame_PieceCell(const Piece *piece, int index);
TetrisSpawnResult TetrisGame_Spawn(void);
int TetrisGame_Shift(int direction);
int TetrisGame_Rotate(void);
int TetrisGame_Lower(int fast_drop);
unsigned int TetrisGame_Lock(void);

#endif
