#include "tetris_game.h"

#include <string.h>

enum
{
  SPAWN_COL = 4,
  RNG_SAMPLE_LIMIT = 8,
  POINTS_PER_ROW = 100,
  POINTS_PER_FAST_DROP_CELL = 1
};

typedef struct
{
  Cell offsets[PIECE_CELL_COUNT];
  int rotation_box;
} PieceShape;

static const PieceShape shapes[PIECE_TYPE_COUNT] = {
  [PIECE_O] = { {{0, 0}, {1, 0}, {0, 1}, {1, 1}}, 2 },
  [PIECE_I] = { {{0, 1}, {1, 1}, {2, 1}, {3, 1}}, 4 },
  [PIECE_T] = { {{1, 0}, {0, 1}, {1, 1}, {2, 1}}, 3 },
  [PIECE_S] = { {{1, 0}, {2, 0}, {0, 1}, {1, 1}}, 3 },
  [PIECE_Z] = { {{0, 0}, {1, 0}, {1, 1}, {2, 1}}, 3 },
  [PIECE_J] = { {{0, 0}, {0, 1}, {1, 1}, {2, 1}}, 3 },
  [PIECE_L] = { {{2, 0}, {0, 1}, {1, 1}, {2, 1}}, 3 }
};

static TetrisState state;
static uint8_t piece_bag[PIECE_TYPE_COUNT];
static uint8_t next_piece_index;
static int upcoming_count;
static TetrisRandomSample read_random_sample;

void TetrisGame_Reset(TetrisRandomSample random_sample)
{
  memset(state.settled_cells, 0, sizeof(state.settled_cells));
  state.score = 0;
  next_piece_index = PIECE_TYPE_COUNT;
  upcoming_count = 0;
  read_random_sample = random_sample;
}

const TetrisState *TetrisGame_State(void)
{
  return &state;
}

const Cell *TetrisGame_ShapeOffsets(uint8_t type)
{
  return shapes[type].offsets;
}

Cell TetrisGame_PieceCell(const Piece *piece, int index)
{
  return (Cell){
    piece->origin.col + piece->offsets[index].col,
    piece->origin.row + piece->offsets[index].row
  };
}

static int can_place_piece(const Piece *piece)
{
  for (int i = 0; i < PIECE_CELL_COUNT; ++i)
  {
    Cell cell = TetrisGame_PieceCell(piece, i);
    if (cell.col < 0 || cell.col >= BOARD_COLS || cell.row < 0 ||
        cell.row >= BOARD_ROWS || state.settled_cells[cell.row][cell.col])
    {
      return 0;
    }
  }

  return 1;
}

static int try_move(const Piece *next)
{
  if (!can_place_piece(next))
  {
    return 0;
  }
  state.active_piece = *next;
  return 1;
}

int TetrisGame_Shift(int direction)
{
  Piece shifted = state.active_piece;
  shifted.origin.col += direction;
  return try_move(&shifted);
}

static void add_points(uint32_t points)
{
  state.score += points > UINT32_MAX - state.score ? UINT32_MAX - state.score : points;
}

int TetrisGame_Rotate(void)
{
  if (state.active_piece.type == PIECE_O)
  {
    return 0;
  }

  Piece rotated = state.active_piece;
  int last = shapes[rotated.type].rotation_box - 1;
  int top_row = BOARD_ROWS;
  for (int i = 0; i < PIECE_CELL_COUNT; ++i)
  {
    Cell offset = state.active_piece.offsets[i];
    rotated.offsets[i] = (Cell){last - offset.row, offset.col};
    int row = rotated.origin.row + rotated.offsets[i].row;
    if (row < top_row)
    {
      top_row = row;
    }
  }
  if (top_row < 0)
  {
    rotated.origin.row -= top_row;
  }

  return try_move(&rotated);
}

int TetrisGame_Lower(int fast_drop)
{
  Piece lowered = state.active_piece;
  ++lowered.origin.row;
  if (!try_move(&lowered))
  {
    return 0;
  }
  if (fast_drop)
  {
    add_points(POINTS_PER_FAST_DROP_CELL);
  }
  return 1;
}

static int spawn_piece(uint8_t type)
{
  Piece spawned = { .origin = {SPAWN_COL, 0}, .type = type };
  int top_offset = shapes[type].offsets[0].row;
  for (int i = 0; i < PIECE_CELL_COUNT; ++i)
  {
    spawned.offsets[i] = shapes[type].offsets[i];
    if (spawned.offsets[i].row < top_offset)
    {
      top_offset = spawned.offsets[i].row;
    }
  }
  /* Align the first occupied row with the ceiling, including the I piece. */
  spawned.origin.row -= top_offset;

  if (!can_place_piece(&spawned))
  {
    return 0;
  }

  state.active_piece = spawned;
  return 1;
}

static int random_index(uint32_t count, uint32_t *index)
{
  /* Drop the extra values from the 32-bit range to avoid modulo bias. */
  uint32_t minimum = (UINT32_MAX - count + 1U) % count;
  for (int attempt = 0; attempt < RNG_SAMPLE_LIMIT; ++attempt)
  {
    uint32_t sample;
    if (!read_random_sample(&sample))
    {
      return 0;
    }
    if (sample >= minimum)
    {
      *index = sample % count;
      return 1;
    }
  }
  return 0;
}

static int refill_piece_bag(void)
{
  for (uint8_t type = 0; type < PIECE_TYPE_COUNT; ++type)
  {
    piece_bag[type] = type;
  }

  /* Fisher-Yates: swap each slot with a uniformly chosen remaining slot. */
  for (uint32_t count = PIECE_TYPE_COUNT; count > 1; --count)
  {
    uint32_t index;
    if (!random_index(count, &index))
    {
      return 0;
    }
    uint8_t saved = piece_bag[count - 1];
    piece_bag[count - 1] = piece_bag[index];
    piece_bag[index] = saved;
  }

  next_piece_index = 0;
  return 1;
}

TetrisSpawnResult TetrisGame_Spawn(void)
{
  /* Keep one piece for this spawn and three for the preview. */
  while (upcoming_count < PREVIEW_COUNT + 1)
  {
    if (next_piece_index == PIECE_TYPE_COUNT && !refill_piece_bag())
    {
      return TETRIS_SPAWN_RNG_ERROR;
    }
    state.upcoming_pieces[upcoming_count++] = piece_bag[next_piece_index++];
  }

  if (!spawn_piece(state.upcoming_pieces[0]))
  {
    return TETRIS_SPAWN_BLOCKED;
  }

  memmove(state.upcoming_pieces, state.upcoming_pieces + 1, PREVIEW_COUNT * sizeof(state.upcoming_pieces[0]));
  --upcoming_count;
  return TETRIS_SPAWN_OK;
}

static unsigned int clear_full_rows(void)
{
  int write_row = BOARD_ROWS - 1;
  for (int row = BOARD_ROWS - 1; row >= 0; --row)
  {
    int col = 0;
    while (col < BOARD_COLS && state.settled_cells[row][col] != 0)
    {
      ++col;
    }
    if (col == BOARD_COLS)
    {
      continue;
    }

    if (write_row != row)
    {
      memcpy(state.settled_cells[write_row], state.settled_cells[row], sizeof(state.settled_cells[row]));
    }
    --write_row;
  }

  unsigned int cleared = write_row + 1;
  memset(state.settled_cells, 0, cleared * sizeof(state.settled_cells[0]));
  return cleared;
}

unsigned int TetrisGame_Lock(void)
{
  for (int i = 0; i < PIECE_CELL_COUNT; ++i)
  {
    Cell cell = TetrisGame_PieceCell(&state.active_piece, i);
    state.settled_cells[cell.row][cell.col] = state.active_piece.type + 1;
  }

  unsigned int cleared = clear_full_rows();
  add_points(cleared * POINTS_PER_ROW);
  return cleared;
}
