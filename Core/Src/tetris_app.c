#include "tetris_app.h"
#include "buttons.h"
#include "buzzer.h"
#include "high_score.h"
#include "tetris_display.h"
#include "tetris_game.h"

enum { FAST_DROP_INTERVAL_MS = 80 };

typedef enum
{
  SCREEN_LOBBY,
  SCREEN_CALIBRATE,
  SCREEN_PLAYING,
  SCREEN_PAUSED,
  SCREEN_SETTINGS,
  SCREEN_GAME_OVER
} Screen;

typedef struct
{
  const char *name;
  uint32_t drop_interval_ms;
} Difficulty;

static const Difficulty difficulties[] = {{"EASY", 1000}, {"NORMAL", 700}, {"HARD", 400}};

static uint32_t last_drop_at;
static uint32_t paused_at;
static Screen screen = SCREEN_LOBBY;
static Screen settings_return;
static int touch_ready;
static int difficulty = 1;
static RNG_HandleTypeDef *game_rng;

static int read_random_sample(uint32_t *sample)
{
  return HAL_RNG_GenerateRandomNumber(game_rng, sample) == HAL_OK &&
         !__HAL_RNG_GET_FLAG(game_rng, RNG_FLAG_CECS) &&
         !__HAL_RNG_GET_FLAG(game_rng, RNG_FLAG_SECS);
}

static void end_game(const char *message)
{
  screen = SCREEN_GAME_OVER;
  Buzzer_Stop();
  HighScore_Save(TetrisGame_State()->score);
  TetrisDisplay_GameOver(message);
}

static void spawn_next_piece(void)
{
  switch (TetrisGame_Spawn())
  {
    case TETRIS_SPAWN_OK:
      TetrisDisplay_Piece(&TetrisGame_State()->active_piece);
      TetrisDisplay_Preview(TetrisGame_State());
      break;

    case TETRIS_SPAWN_BLOCKED:
      end_game("GAME OVER");
      Buzzer_Play(BUZZER_GAME_OVER);
      break;

    case TETRIS_SPAWN_RNG_ERROR:
      end_game("RNG ERROR");
      break;
  }
}

static void start_game(void)
{
  Buzzer_Stop();
  TetrisGame_Reset(read_random_sample);
  screen = SCREEN_PLAYING;
  TetrisDisplay_Game(TetrisGame_State(), difficulties[difficulty].name);
  spawn_next_piece();
  if (screen == SCREEN_PLAYING) Buzzer_Play(BUZZER_START);
  last_drop_at = HAL_GetTick();
}

static void lock_piece(void)
{
  unsigned int cleared = TetrisGame_Lock();
  if (cleared > 0)
  {
    TetrisDisplay_SettledCells(TetrisGame_State());
    TetrisDisplay_Score(TetrisGame_State()->score);
  }

  spawn_next_piece();
  if (screen != SCREEN_PLAYING)
  {
    return;
  }
  if (cleared > 0)
  {
    Buzzer_Play(BUZZER_CLEAR);
  }
  else if (!Buzzer_IsPlaying())
  {
    Buzzer_Play(BUZZER_LOCK);
  }
}

static void show_lobby(void)
{
  screen = SCREEN_LOBBY;
  TetrisDisplay_Lobby(HighScore_Get(), difficulties[difficulty].name, 0);
}

static void show_pause(void)
{
  screen = SCREEN_PAUSED;
  TetrisDisplay_Pause(TetrisGame_State()->score, 0);
}

static void resume_game(void)
{
  Buzzer_Stop();
  TetrisDisplay_Game(TetrisGame_State(), difficulties[difficulty].name);
  TetrisDisplay_Piece(&TetrisGame_State()->active_piece);
  TetrisDisplay_Preview(TetrisGame_State());
  Buzzer_Play(BUZZER_TAP);
  last_drop_at += HAL_GetTick() - paused_at;
  screen = SCREEN_PLAYING;
}

static void show_settings(void)
{
  settings_return = screen;
  screen = SCREEN_SETTINGS;
  TetrisDisplay_Settings(Buzzer_GetVolume());
  Buzzer_Play(BUZZER_TAP);
}

static void update_menu(Touch touch)
{
  int x = touch.x, y = touch.y;
  if (!touch.pressed) return;
  if (screen == SCREEN_GAME_OVER)
  {
    if (y < 270) return;
    if (x < 120) start_game();
    else
    {
      Buzzer_Stop();
      show_lobby();
      Buzzer_Play(BUZZER_TAP);
    }
    return;
  }

  if (x < 30 || x >= 210) return;
  if (screen == SCREEN_SETTINGS)
  {
    if (y >= 185 && y < 227 && (x < 115 || x >= 125))
    {
      int volume = Buzzer_GetVolume() + (x < 120 ? -1 : 1);
      if (volume >= 0 && volume <= BUZZER_VOLUME_MAX)
      {
        Buzzer_SetVolume(volume);
        TetrisDisplay_Volume(volume);
      }
      Buzzer_Play(BUZZER_VOLUME_SAMPLE);
    }
    else if (y >= 235 && y < 267)
    {
      Buzzer_Play(BUZZER_TEST);
    }
    else if (y >= 275 && y < 307)
    {
      Buzzer_Stop();
      if (settings_return == SCREEN_PAUSED) show_pause();
      else show_lobby();
      Buzzer_Play(BUZZER_TAP);
    }
    return;
  }

  if (y < 151 || y >= 261 || (y - 151) % 39 >= 32) return;
  int row = (y - 151) / 39;
  if (screen == SCREEN_LOBBY)
  {
    if (row == 0) start_game();
    else if (row == 1)
    {
      Buzzer_Play(BUZZER_TAP);
      difficulty = (difficulty + 1) % (sizeof(difficulties) / sizeof(difficulties[0]));
      TetrisDisplay_LobbyOptions(difficulties[difficulty].name, 0);
    }
    else show_settings();
  }
  else if (row == 0) resume_game();
  else if (row == 1) show_settings();
  else
  {
    HighScore_Save(TetrisGame_State()->score);
    show_lobby();
    Buzzer_Play(BUZZER_TAP);
  }
}

void TetrisApp_Init(RNG_HandleTypeDef *rng, TIM_HandleTypeDef *timer)
{
  game_rng = rng;
  Buzzer_Init(timer);
  TetrisDisplay_Init();
  HighScore_Load();
  touch_ready = Touch_Init();
  show_lobby();
  if (!touch_ready) TetrisDisplay_TouchError();
}

void TetrisApp_Update(void)
{
  uint32_t now = HAL_GetTick();
  Buzzer_Update(now);
  if (!touch_ready) return;
  Touch touch = Touch_Read(now);
  static int second_point;
  if (screen == SCREEN_CALIBRATE)
  {
    if (touch.pressed)
    {
      if (Touch_Calibrate(second_point) && second_point)
        show_lobby();
      else
      {
        second_point = !second_point;
        TetrisDisplay_Calibrate(second_point);
      }
    }
    return;
  }
  if (screen == SCREEN_LOBBY)
  {
    static uint32_t pressed_at;
    if (touch.pressed) pressed_at = now;
    if (touch.held && touch.x < 30 && now - pressed_at >= 1000)
    {
      screen = SCREEN_CALIBRATE;
      second_point = 0;
      TetrisDisplay_Calibrate(0);
      return;
    }
  }

  if (screen != SCREEN_PLAYING)
  {
    update_menu(touch);
    return;
  }
  if (touch.pressed && touch.x >= 154 && touch.x < 224 && touch.y >= 224 && touch.y < 264)
  {
    paused_at = now;
    Buzzer_Stop();
    show_pause();
    Buzzer_Play(BUZZER_PAUSE);
    return;
  }

  int key = touch.held && touch.y >= 270 && touch.x < 240 ? touch.x / 60 : -1;
  int direction = touch.pressed ? (key == 1) - (key == 0) : 0;
  int fast_drop = key == 3;
  if (touch.pressed && fast_drop) Buzzer_Play(BUZZER_TAP);
  const TetrisState *state = TetrisGame_State();
  Piece previous = state->active_piece;
  if (direction)
  {
    Buzzer_Play(BUZZER_TAP);
    if (TetrisGame_Shift(direction))
      TetrisDisplay_Move(&previous, &state->active_piece);
  }

  previous = state->active_piece;
  if (touch.pressed && key == 2)
  {
    Buzzer_Play(BUZZER_TURN);
    if (TetrisGame_Rotate())
      TetrisDisplay_Move(&previous, &state->active_piece);
  }

  uint32_t drop_interval = fast_drop ? FAST_DROP_INTERVAL_MS : difficulties[difficulty].drop_interval_ms;
  if (now - last_drop_at < drop_interval)
  {
    return;
  }

  last_drop_at = now;
  previous = state->active_piece;
  if (TetrisGame_Lower(fast_drop))
  {
    TetrisDisplay_Move(&previous, &state->active_piece);
    if (fast_drop)
    {
      TetrisDisplay_Score(state->score);
    }
  }
  else
  {
    lock_piece();
  }
}
