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
static int lobby_selection;
static int pause_selection;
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
  TetrisDisplay_Lobby(HighScore_Get(), difficulties[difficulty].name, lobby_selection);
}

static void show_pause(void)
{
  screen = SCREEN_PAUSED;
  TetrisDisplay_Pause(TetrisGame_State()->score, pause_selection);
}

static void resume_game(void)
{
  Buzzer_Stop();
  TetrisDisplay_Game(TetrisGame_State(), difficulties[difficulty].name);
  TetrisDisplay_Piece(&TetrisGame_State()->active_piece);
  TetrisDisplay_Preview(TetrisGame_State());
  last_drop_at += HAL_GetTick() - paused_at;
  screen = SCREEN_PLAYING;
}

static void show_settings(void)
{
  settings_return = screen;
  screen = SCREEN_SETTINGS;
  TetrisDisplay_Settings(Buzzer_GetVolume());
}

static void update_menu(int direction, int select, int back)
{
  switch (screen)
  {
    case SCREEN_LOBBY:
      if (direction)
      {
        lobby_selection = (lobby_selection + direction + 3) % 3;
        TetrisDisplay_LobbyOptions(difficulties[difficulty].name, lobby_selection);
      }
      else if (select && lobby_selection == 0)
      {
        start_game();
      }
      else if (select && lobby_selection == 1)
      {
        difficulty = (difficulty + 1) % (sizeof(difficulties) / sizeof(difficulties[0]));
        TetrisDisplay_LobbyOptions(difficulties[difficulty].name, lobby_selection);
      }
      else if (select)
      {
        show_settings();
      }
      break;

    case SCREEN_PAUSED:
      if (back || (select && pause_selection == 0))
      {
        resume_game();
      }
      else if (direction)
      {
        pause_selection = (pause_selection + direction + 3) % 3;
        TetrisDisplay_PauseOptions(pause_selection);
      }
      else if (select && pause_selection == 1)
      {
        show_settings();
      }
      else if (select)
      {
        HighScore_Save(TetrisGame_State()->score);
        lobby_selection = 0;
        show_lobby();
      }
      break;

    case SCREEN_SETTINGS:
    {
      int volume = Buzzer_GetVolume();
      if (select || back)
      {
        Buzzer_Stop();
        if (settings_return == SCREEN_PAUSED)
        {
          show_pause();
        }
        else
        {
          show_lobby();
        }
      }
      else if (direction && volume + direction >= 0 && volume + direction <= BUZZER_VOLUME_MAX)
      {
        Buzzer_SetVolume(volume + direction);
        TetrisDisplay_Volume(volume + direction);
        Buzzer_Play(BUZZER_VOLUME_SAMPLE);
      }
      break;
    }

    case SCREEN_GAME_OVER:
      if (back)
      {
        Buzzer_Stop();
        lobby_selection = 0;
        show_lobby();
      }
      else if (select)
      {
        start_game();
      }
      break;

    case SCREEN_PLAYING:
      break;
  }
}

void TetrisApp_Init(RNG_HandleTypeDef *rng, TIM_HandleTypeDef *timer)
{
  game_rng = rng;
  TetrisDisplay_Init();
  Buzzer_Init(timer);
  HighScore_Load();
  show_lobby();
}

void TetrisApp_Update(void)
{
  uint32_t now = HAL_GetTick();
  Buzzer_Update(now);
  TetrisButtons buttons = Buttons_Read(now);

  if (screen != SCREEN_PLAYING)
  {
    update_menu(buttons.direction, buttons.select, buttons.back);
    return;
  }
  if (buttons.back)
  {
    paused_at = now;
    pause_selection = 0;
    Buzzer_Stop();
    show_pause();
    return;
  }

  const TetrisState *state = TetrisGame_State();
  Piece previous = state->active_piece;
  if (buttons.direction && TetrisGame_Shift(buttons.direction))
  {
    TetrisDisplay_Move(&previous, &state->active_piece);
  }

  previous = state->active_piece;
  if (buttons.select && TetrisGame_Rotate())
  {
    TetrisDisplay_Move(&previous, &state->active_piece);
  }

  uint32_t drop_interval = buttons.fast_drop ? FAST_DROP_INTERVAL_MS : difficulties[difficulty].drop_interval_ms;
  if (now - last_drop_at < drop_interval)
  {
    return;
  }

  last_drop_at = now;
  previous = state->active_piece;
  if (TetrisGame_Lower(buttons.fast_drop))
  {
    TetrisDisplay_Move(&previous, &state->active_piece);
    if (buttons.fast_drop)
    {
      TetrisDisplay_Score(state->score);
    }
  }
  else
  {
    lock_piece();
  }
}
