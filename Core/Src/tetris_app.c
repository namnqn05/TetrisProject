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
static int selection;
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
  selection = 0;
  screen = SCREEN_LOBBY;
  TetrisDisplay_Lobby(HighScore_Get(), difficulties[difficulty].name, selection);
}

static void show_pause(void)
{
  selection = 0;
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

static void update_menu(uint32_t keys)
{
  if (!keys) return;
  if (screen == SCREEN_GAME_OVER)
  {
    if (keys & BTN_TURN) start_game();
    else if (keys & BTN_USER)
    {
      Buzzer_Stop();
      show_lobby();
      Buzzer_Play(BUZZER_TAP);
    }
    return;
  }

  int direction = !!(keys & BTN_RIGHT) - !!(keys & BTN_LEFT);
  if (screen == SCREEN_SETTINGS)
  {
    if (direction)
    {
      int volume = Buzzer_GetVolume() + direction;
      if (volume >= 0 && volume <= BUZZER_VOLUME_MAX)
      {
        Buzzer_SetVolume(volume);
        TetrisDisplay_Volume(volume);
      }
      Buzzer_Play(BUZZER_VOLUME_SAMPLE);
    }
    else if (keys & BTN_TURN) Buzzer_Play(BUZZER_TEST);
    else if (keys & BTN_USER)
    {
      Buzzer_Stop();
      if (settings_return == SCREEN_PAUSED) show_pause();
      else show_lobby();
      Buzzer_Play(BUZZER_TAP);
    }
    return;
  }

  if (direction)
  {
    selection = (selection + direction + 3) % 3;
    if (screen == SCREEN_LOBBY)
      TetrisDisplay_LobbyOptions(difficulties[difficulty].name, selection);
    else TetrisDisplay_PauseOptions(selection);
    Buzzer_Play(BUZZER_TAP);
    return;
  }
  if (screen == SCREEN_PAUSED && (keys & BTN_USER))
  {
    resume_game();
    return;
  }
  if (!(keys & BTN_TURN)) return;
  int row = selection;
  if (screen == SCREEN_LOBBY)
  {
    if (row == 0) start_game();
    else if (row == 1)
    {
      Buzzer_Play(BUZZER_TAP);
      difficulty = (difficulty + 1) % (sizeof(difficulties) / sizeof(difficulties[0]));
      TetrisDisplay_LobbyOptions(difficulties[difficulty].name, selection);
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
  Buttons_Init();
  show_lobby();

}

void TetrisApp_Update(void)
{
  uint32_t now = HAL_GetTick();
  Buzzer_Update(now);
  Buttons buttons = Buttons_Read(now);
  if (screen != SCREEN_PLAYING)
  {
    update_menu(buttons.pressed);
    return;
  }
  if (buttons.pressed & BTN_USER)
  {
    paused_at = now;
    Buzzer_Stop();
    show_pause();
    Buzzer_Play(BUZZER_PAUSE);
    return;
  }

  int direction = !!(buttons.pressed & BTN_RIGHT) - !!(buttons.pressed & BTN_LEFT);
  int fast_drop = !!(buttons.held & BTN_DROP);
  if (buttons.pressed & BTN_DROP) Buzzer_Play(BUZZER_TAP);
  const TetrisState *state = TetrisGame_State();
  Piece previous = state->active_piece;
  if (direction)
  {
    Buzzer_Play(BUZZER_TAP);
    if (TetrisGame_Shift(direction))
      TetrisDisplay_Move(&previous, &state->active_piece);
  }

  previous = state->active_piece;
  if (buttons.pressed & BTN_TURN)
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
