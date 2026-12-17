#include "tetris_display.h"
#include "buttons.h"
#include "buzzer.h"
#include "game_background.h"
#include "main.h"
#include "stm32f429i_discovery_lcd.h"

#include <stdio.h>
#include <string.h>

enum
{
  BOARD_X = 16,
  BOARD_Y = 24,
  CELL_SIZE = 12,
  PREVIEW_X = BOARD_X + BOARD_COLS * CELL_SIZE + 18,
  PREVIEW_Y = BOARD_Y + 22,
  PREVIEW_WIDTH = 70,
  PREVIEW_HEIGHT = 42,
  PREVIEW_GAP = 8,
  PREVIEW_CELL_SIZE = 10,
  SCORE_Y = 3
};

#define UI_PANEL       0xFF111C30U
#define UI_WIDGET      0xFF1C2D46U
#define UI_OUTLINE     0xFF324967U
#define UI_ACCENT      0xFF71E8EDU
#define UI_SECONDARY   0xFFAAC0D9U
#define BOARD_EMPTY    0xFF0B1323U

static const uint32_t piece_colors[PIECE_TYPE_COUNT] = {
  [PIECE_O] = LCD_COLOR_YELLOW,
  [PIECE_I] = LCD_COLOR_CYAN,
  [PIECE_T] = LCD_COLOR_MAGENTA,
  [PIECE_S] = LCD_COLOR_GREEN,
  [PIECE_Z] = LCD_COLOR_RED,
  [PIECE_J] = LCD_COLOR_BLUE,
  [PIECE_L] = LCD_COLOR_ORANGE
};

void TetrisDisplay_Init(void)
{
  if (BSP_LCD_Init() != LCD_OK)
  {
    Error_Handler();
  }
  BSP_LCD_LayerDefaultInit(0, LCD_FRAME_BUFFER);
  BSP_LCD_SelectLayer(0);
}

static void fill_rect(int x, int y, int width, int height, uint32_t color)
{
  BSP_LCD_SetTextColor(color);
  BSP_LCD_FillRect(x, y, width, height);
}

static void draw_label(int x, int y, int width, const char *text, sFONT *font,
                       uint32_t color, uint32_t background)
{
  int text_width = (int)strlen(text) * font->Width;
  if (width > text_width)
  {
    x += (width - text_width) / 2;
  }
  BSP_LCD_SetFont(font);
  BSP_LCD_SetBackColor(background);
  BSP_LCD_SetTextColor(color);
  BSP_LCD_DisplayStringAt(x, y, (uint8_t *)text, LEFT_MODE);
}

static void draw_background(void)
{
  /* Layer 0 uses the 240x320 ARGB8888 framebuffer. Expand the RGB565 art 2x. */
  volatile uint32_t *frame = (volatile uint32_t *)LCD_FRAME_BUFFER;
  for (int y = 0; y < BACKGROUND_HEIGHT; ++y)
  {
    volatile uint32_t *top = frame + y * 4 * BACKGROUND_WIDTH;
    volatile uint32_t *bottom = top + 2 * BACKGROUND_WIDTH;
    for (int x = 0; x < BACKGROUND_WIDTH; ++x)
    {
      uint32_t pixel = game_background[y][x];
      uint32_t color = 0xFF000000U | ((pixel & 0xF800U) << 8) |
                        ((pixel & 0x07E0U) << 5) | ((pixel & 0x001FU) << 3);
      top[2 * x] = top[2 * x + 1] = color;
      bottom[2 * x] = bottom[2 * x + 1] = color;
    }
  }
}

static void draw_cell(int col, int row, uint32_t color)
{
  BSP_LCD_SetTextColor(color);
  BSP_LCD_FillRect(BOARD_X + col * CELL_SIZE + 1, BOARD_Y + row * CELL_SIZE + 1,
                   CELL_SIZE - 1, CELL_SIZE - 1);
}

void TetrisDisplay_Piece(const Piece *piece)
{
  for (int i = 0; i < PIECE_CELL_COUNT; ++i)
  {
    Cell cell = TetrisGame_PieceCell(piece, i);
    draw_cell(cell.col, cell.row, piece_colors[piece->type]);
  }
}

void TetrisDisplay_SettledCells(const TetrisState *state)
{
  for (int row = 0; row < BOARD_ROWS; ++row)
  {
    for (int col = 0; col < BOARD_COLS; ++col)
    {
      uint8_t cell = state->settled_cells[row][col];
      uint32_t color = cell ? piece_colors[cell - 1] : BOARD_EMPTY;
      draw_cell(col, row, color);
    }
  }
}

static void draw_board(const TetrisState *state)
{
  BSP_LCD_SetTextColor(UI_OUTLINE);
  BSP_LCD_FillRect(BOARD_X, BOARD_Y, BOARD_COLS * CELL_SIZE + 1,
                   BOARD_ROWS * CELL_SIZE + 1);
  TetrisDisplay_SettledCells(state);
}

void TetrisDisplay_Score(uint32_t score)
{
  char text[sizeof("SCORE 4294967295")];
  snprintf(text, sizeof(text), "SCORE %lu", (unsigned long)score);
  fill_rect(BOARD_X, SCORE_Y, 208, 17, UI_PANEL);
  draw_label(BOARD_X + 6, SCORE_Y, 0, text, &Font16, LCD_COLOR_WHITE, UI_PANEL);
}

void TetrisDisplay_Preview(const TetrisState *state)
{
  for (int slot = 0; slot < PREVIEW_COUNT; ++slot)
  {
    uint8_t type = state->upcoming_pieces[slot];
    const Cell *offsets = TetrisGame_ShapeOffsets(type);
    Cell min = offsets[0];
    Cell max = min;
    for (int i = 1; i < PIECE_CELL_COUNT; ++i)
    {
      Cell offset = offsets[i];
      if (offset.col < min.col) { min.col = offset.col; }
      if (offset.row < min.row) { min.row = offset.row; }
      if (offset.col > max.col) { max.col = offset.col; }
      if (offset.row > max.row) { max.row = offset.row; }
    }

    int slot_y = PREVIEW_Y + slot * (PREVIEW_HEIGHT + PREVIEW_GAP);
    int width = (max.col - min.col + 1) * PREVIEW_CELL_SIZE;
    int height = (max.row - min.row + 1) * PREVIEW_CELL_SIZE;
    int x = PREVIEW_X + (PREVIEW_WIDTH - width) / 2;
    int y = slot_y + (PREVIEW_HEIGHT - height) / 2;

    BSP_LCD_SetTextColor(UI_PANEL);
    BSP_LCD_FillRect(PREVIEW_X + 1, slot_y + 1, PREVIEW_WIDTH - 2, PREVIEW_HEIGHT - 2);
    BSP_LCD_SetTextColor(piece_colors[type]);
    for (int i = 0; i < PIECE_CELL_COUNT; ++i)
    {
      Cell offset = offsets[i];
      BSP_LCD_FillRect(x + (offset.col - min.col) * PREVIEW_CELL_SIZE,
                       y + (offset.row - min.row) * PREVIEW_CELL_SIZE,
                       PREVIEW_CELL_SIZE - 1, PREVIEW_CELL_SIZE - 1);
    }
  }
}

static int piece_covers_cell(const Piece *piece, Cell cell)
{
  for (int i = 0; i < PIECE_CELL_COUNT; ++i)
  {
    Cell other = TetrisGame_PieceCell(piece, i);
    if (other.col == cell.col && other.row == cell.row)
    {
      return 1;
    }
  }
  return 0;
}

void TetrisDisplay_Move(const Piece *previous, const Piece *next)
{
  for (int i = 0; i < PIECE_CELL_COUNT; ++i)
  {
    Cell cell = TetrisGame_PieceCell(previous, i);
    if (!piece_covers_cell(next, cell))
    {
      draw_cell(cell.col, cell.row, BOARD_EMPTY);
    }
  }

  TetrisDisplay_Piece(next);
}

static void draw_key(int x, int y, int width, int height, const char *label)
{
  fill_rect(x, y, width, height, UI_WIDGET);
  draw_label(x, y + (height - 16) / 2, width, label, &Font16, UI_ACCENT, UI_WIDGET);
}

void TetrisDisplay_Game(const TetrisState *state, const char *level)
{
  draw_background();
  draw_board(state);
  TetrisDisplay_Score(state->score);
  fill_rect(PREVIEW_X, BOARD_Y, PREVIEW_WIDTH, 18, UI_PANEL);
  draw_label(PREVIEW_X, BOARD_Y + 1, PREVIEW_WIDTH, "NEXT", &Font16, UI_ACCENT, UI_PANEL);
  for (int slot = 0; slot < PREVIEW_COUNT; ++slot)
  {
    fill_rect(PREVIEW_X, PREVIEW_Y + slot * (PREVIEW_HEIGHT + PREVIEW_GAP),
              PREVIEW_WIDTH, PREVIEW_HEIGHT, UI_OUTLINE);
  }
  fill_rect(PREVIEW_X, 200, PREVIEW_WIDTH, 20, UI_PANEL);
  draw_label(PREVIEW_X, 204, PREVIEW_WIDTH, level,
             &Font12, UI_SECONDARY, UI_PANEL);
  draw_key(PREVIEW_X, 224, PREVIEW_WIDTH, 40, "PAUSE");
  static const char *keys[] = {"<", ">", "TURN", "DROP"};
  for (int i = 0; i < 4; ++i)
    draw_key(i * 60 + 2, 270, 56, 46, keys[i]);
}

static void draw_menu_frame(const char *title)
{
  draw_background();
  fill_rect(22, 26, 196, 50, UI_PANEL);
  fill_rect(22, 74, 196, 2, UI_ACCENT);
  draw_label(22, 38, 196, title, &Font24, LCD_COLOR_WHITE, UI_PANEL);
}

static void draw_menu_hint(int y, const char *text)
{
  fill_rect(16, y, 208, 16, UI_PANEL);
  draw_label(16, y + 2, 208, text, &Font12, UI_SECONDARY, UI_PANEL);
}

static void draw_score_card(const char *label, uint32_t value)
{
  char text[sizeof("4294967295")];
  snprintf(text, sizeof(text), "%lu", (unsigned long)value);
  fill_rect(30, 93, 180, 44, UI_PANEL);
  draw_label(30, 97, 180, label, &Font12, UI_SECONDARY, UI_PANEL);
  draw_label(30, 113, 180, text, &Font20, UI_ACCENT, UI_PANEL);
}

static void draw_menu_button(int y, const char *label, int selected)
{
  uint32_t background = selected ? UI_ACCENT : UI_WIDGET;
  uint32_t color = selected ? UI_PANEL : LCD_COLOR_WHITE;
  fill_rect(30, y, 180, 32, background);
  draw_label(30, y + 8, 180, label, &Font16, color, background);
}

void TetrisDisplay_LobbyOptions(const char *level, int selection)
{
  char text[sizeof("LEVEL: NORMAL")];
  snprintf(text, sizeof(text), "LEVEL: %s", level);
  draw_menu_button(151, "PLAY", selection == 0);
  draw_menu_button(190, text, selection == 1);
  draw_menu_button(229, "SETTINGS", selection == 2);
}

void TetrisDisplay_Lobby(uint32_t high_score, const char *level, int selection)
{
  draw_menu_frame("TETRIS");
  draw_score_card("HIGH SCORE", high_score);
  TetrisDisplay_LobbyOptions(level, selection);
  draw_menu_hint(286, "HOLD LEFT EDGE TO CALIBRATE");
}

void TetrisDisplay_Calibrate(int second)
{
  int x = second ? CAL_RIGHT : CAL_LEFT;
  int y = second ? CAL_BOTTOM : CAL_TOP;
  fill_rect(0, 0, 240, 320, UI_PANEL);
  draw_label(0, 122, 240, "CALIBRATE", &Font20, UI_ACCENT, UI_PANEL);
  draw_menu_hint(156, second ? "2/2  TAP THE CROSS" : "1/2  TAP THE CROSS");
  draw_menu_hint(182, "LIFT AFTER EACH TAP");
  fill_rect(x - 14, y - 1, 29, 3, UI_ACCENT);
  fill_rect(x - 1, y - 14, 3, 29, UI_ACCENT);
}

void TetrisDisplay_PauseOptions(int selection)
{
  draw_menu_button(151, "CONTINUE", selection == 0);
  draw_menu_button(190, "SETTINGS", selection == 1);
  draw_menu_button(229, "QUIT", selection == 2);
}

void TetrisDisplay_Pause(uint32_t score, int selection)
{
  draw_menu_frame("PAUSED");
  draw_score_card("SCORE", score);
  TetrisDisplay_PauseOptions(selection);
  draw_menu_hint(286, "TAP AN OPTION");
}

void TetrisDisplay_Volume(int volume)
{
  char text[sizeof("VOLUME 5/5")];
  snprintf(text, sizeof(text), "VOLUME %d/%d", volume, BUZZER_VOLUME_MAX);
  fill_rect(30, 118, 180, 64, UI_PANEL);
  draw_label(30, 126, 180, text, &Font16, LCD_COLOR_WHITE, UI_PANEL);
  for (int step = 0; step < BUZZER_VOLUME_MAX; ++step)
  {
    fill_rect(46 + step * 30, 157, 27, 18, step < volume ? UI_ACCENT : UI_WIDGET);
  }
}

void TetrisDisplay_Settings(int volume)
{
  draw_menu_frame("SETTINGS");
  TetrisDisplay_Volume(volume);
  draw_key(30, 185, 85, 42, "-");
  draw_key(125, 185, 85, 42, "+");
  draw_menu_button(235, "TEST SOUND", 1);
  draw_menu_button(275, "BACK", 0);
}

void TetrisDisplay_GameOver(const char *message)
{
  fill_rect(0, 222, 240, 98, UI_PANEL);
  draw_label(0, 236, 240, message, &Font16, UI_ACCENT, UI_PANEL);
  draw_key(2, 270, 116, 46, "RETRY");
  draw_key(122, 270, 116, 46, "LOBBY");
}

void TetrisDisplay_TouchError(void)
{
  draw_menu_frame("TOUCH ERROR");
  draw_menu_hint(151, "CHECK STMPE811 / I2C3");
  draw_menu_hint(190, "RESET TO RETRY");
}
