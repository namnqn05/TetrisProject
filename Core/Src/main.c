/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "stm32f429i_discovery_lcd.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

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

typedef struct
{
  GPIO_TypeDef *port;
  uint16_t pin;
  GPIO_PinState raw_level;
  GPIO_PinState stable_level;
  uint32_t changed_at;
} Button;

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
  Cell offsets[PIECE_CELL_COUNT];
  int rotation_box;
  uint32_t color;
} PieceShape;

typedef struct
{
  uint16_t frequency_hz;
  uint16_t duration_ms;
} BuzzerNote;

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

enum
{
  BOARD_COLS = 10,
  BOARD_ROWS = 20,
  BOARD_X = 16,
  BOARD_Y = 24,
  CELL_SIZE = 12,
  SPAWN_COL = 4,
  SPAWN_ROW = 2,
  BUTTON_DEBOUNCE_MS = 25,
  DROP_INTERVAL_MS = 700,
  FAST_DROP_INTERVAL_MS = 80,
  RNG_SAMPLE_LIMIT = 8,
  POINTS_PER_ROW = 100,
  SCORE_Y = 3,
  GAME_OVER_Y = 274,
  RESTART_HINT_Y = 295
};

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
RNG_HandleTypeDef hrng;

TIM_HandleTypeDef htim2;

/* USER CODE BEGIN PV */

static Button left_button = {
  .port = GPIOE, .pin = GPIO_PIN_2, .raw_level = GPIO_PIN_SET, .stable_level = GPIO_PIN_SET
};
static Button right_button = {
  .port = GPIOE, .pin = GPIO_PIN_3, .raw_level = GPIO_PIN_SET, .stable_level = GPIO_PIN_SET
};
static Button rotate_button = {
  .port = GPIOE, .pin = GPIO_PIN_4, .raw_level = GPIO_PIN_SET, .stable_level = GPIO_PIN_SET
};
static Button drop_button = {
  .port = GPIOE, .pin = GPIO_PIN_5, .raw_level = GPIO_PIN_SET, .stable_level = GPIO_PIN_SET
};
static Button restart_button = {
  .port = GPIOD, .pin = GPIO_PIN_2, .raw_level = GPIO_PIN_SET, .stable_level = GPIO_PIN_SET
};

static const PieceShape shapes[PIECE_TYPE_COUNT] = {
  [PIECE_O] = { {{0, 0}, {1, 0}, {0, 1}, {1, 1}}, 2, LCD_COLOR_YELLOW },
  [PIECE_I] = { {{0, 1}, {1, 1}, {2, 1}, {3, 1}}, 4, LCD_COLOR_CYAN },
  [PIECE_T] = { {{1, 0}, {0, 1}, {1, 1}, {2, 1}}, 3, LCD_COLOR_MAGENTA },
  [PIECE_S] = { {{1, 0}, {2, 0}, {0, 1}, {1, 1}}, 3, LCD_COLOR_GREEN },
  [PIECE_Z] = { {{0, 0}, {1, 0}, {1, 1}, {2, 1}}, 3, LCD_COLOR_RED },
  [PIECE_J] = { {{0, 0}, {0, 1}, {1, 1}, {2, 1}}, 3, LCD_COLOR_BLUE },
  [PIECE_L] = { {{2, 0}, {0, 1}, {1, 1}, {2, 1}}, 3, LCD_COLOR_ORANGE }
};

/* A zero frequency is a rest. A zero duration ends the sound. */
static const BuzzerNote lock_sound[] = {{1400, 55}, {0, 0}};
static const BuzzerNote clear_sound[] = {{1600, 70}, {0, 35}, {2200, 100}, {0, 0}};
static const BuzzerNote game_over_sound[] = {
  {1400, 110}, {0, 30}, {1000, 110}, {0, 30}, {650, 170}, {0, 0}
};
static const BuzzerNote *buzzer_note;
static uint32_t note_started_at;
static uint32_t buzzer_counter_hz;

/* Each occupied cell stores the piece type plus one. Zero is empty. */
static uint8_t settled_cells[BOARD_ROWS][BOARD_COLS];
static Piece active_piece;
static uint8_t piece_bag[PIECE_TYPE_COUNT];
static uint8_t next_piece_index;
static uint32_t last_drop_at;
static uint32_t score;
static uint8_t game_over;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_RNG_Init(void);
static void MX_TIM2_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

static void set_buzzer_frequency(uint16_t frequency_hz)
{
  uint32_t duty = 0;
  if (frequency_hz != 0)
  {
    uint32_t period = buzzer_counter_hz / frequency_hz;
    __HAL_TIM_SET_AUTORELOAD(&htim2, period - 1U);
    duty = period / 2U;
  }
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, duty);
  /* Load the buffered compare value and begin the new period immediately. */
  htim2.Instance->EGR = TIM_EGR_UG;
}

static void init_buzzer(void)
{
  uint32_t timer_clock = HAL_RCC_GetPCLK1Freq();
  /* With TIMPRE at its reset setting, a divided APB1 doubles the timer clock. */
  if ((RCC->CFGR & RCC_CFGR_PPRE1) != RCC_CFGR_PPRE1_DIV1)
  {
    timer_clock *= 2U;
  }
  buzzer_counter_hz = timer_clock / (htim2.Init.Prescaler + 1U);

  if (HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
}

static void stop_sound(void)
{
  buzzer_note = NULL;
  set_buzzer_frequency(0);
}

static void play_sound(const BuzzerNote *sound)
{
  buzzer_note = sound;
  note_started_at = HAL_GetTick();
  set_buzzer_frequency(buzzer_note->frequency_hz);
}

static void update_sound(uint32_t now)
{
  if (buzzer_note == NULL || now - note_started_at < buzzer_note->duration_ms)
  {
    return;
  }

  ++buzzer_note;
  if (buzzer_note->duration_ms == 0)
  {
    stop_sound();
    return;
  }

  note_started_at = now;
  set_buzzer_frequency(buzzer_note->frequency_hz);
}

static int button_pressed(Button *button, uint32_t now)
{
  GPIO_PinState level = HAL_GPIO_ReadPin(button->port, button->pin);
  if (level != button->raw_level)
  {
    button->raw_level = level;
    button->changed_at = now;
  }

  if (level != button->stable_level && now - button->changed_at >= BUTTON_DEBOUNCE_MS)
  {
    button->stable_level = level;
    return level == GPIO_PIN_RESET;
  }

  return 0;
}

static void draw_cell(int col, int row, uint32_t color)
{
  BSP_LCD_SetTextColor(color);
  BSP_LCD_FillRect(BOARD_X + col * CELL_SIZE + 1, BOARD_Y + row * CELL_SIZE + 1,
                   CELL_SIZE - 1, CELL_SIZE - 1);
}

static Cell piece_cell(const Piece *piece, int index)
{
  return (Cell){
    piece->origin.col + piece->offsets[index].col,
    piece->origin.row + piece->offsets[index].row
  };
}

static void draw_piece(const Piece *piece)
{
  for (int i = 0; i < PIECE_CELL_COUNT; ++i)
  {
    Cell cell = piece_cell(piece, i);
    draw_cell(cell.col, cell.row, shapes[piece->type].color);
  }
}

static void draw_settled_cells(void)
{
  for (int row = 0; row < BOARD_ROWS; ++row)
  {
    for (int col = 0; col < BOARD_COLS; ++col)
    {
      uint8_t cell = settled_cells[row][col];
      uint32_t color = cell ? shapes[cell - 1].color : LCD_COLOR_BLACK;
      draw_cell(col, row, color);
    }
  }
}

static void draw_board(void)
{
  BSP_LCD_Clear(LCD_COLOR_BLACK);
  BSP_LCD_SetTextColor(LCD_COLOR_DARKGRAY);
  BSP_LCD_FillRect(BOARD_X, BOARD_Y, BOARD_COLS * CELL_SIZE + 1,
                   BOARD_ROWS * CELL_SIZE + 1);
  draw_settled_cells();
}

static void draw_score(void)
{
  char text[sizeof("SCORE: 4294967295")];
  snprintf(text, sizeof(text), "SCORE: %lu", (unsigned long)score);
  BSP_LCD_SetBackColor(LCD_COLOR_BLACK);
  BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
  BSP_LCD_DisplayStringAt(BOARD_X, SCORE_Y, (uint8_t *)text, LEFT_MODE);
}

static int can_place_piece(const Piece *piece)
{
  for (int i = 0; i < PIECE_CELL_COUNT; ++i)
  {
    Cell cell = piece_cell(piece, i);
    if (cell.col < 0 || cell.col >= BOARD_COLS || cell.row < 0 ||
        cell.row >= BOARD_ROWS || settled_cells[cell.row][cell.col])
    {
      return 0;
    }
  }

  return 1;
}

static int piece_covers_cell(const Piece *piece, Cell cell)
{
  for (int i = 0; i < PIECE_CELL_COUNT; ++i)
  {
    Cell other = piece_cell(piece, i);
    if (other.col == cell.col && other.row == cell.row)
    {
      return 1;
    }
  }
  return 0;
}

static void move_piece(const Piece *next)
{
  for (int i = 0; i < PIECE_CELL_COUNT; ++i)
  {
    Cell cell = piece_cell(&active_piece, i);
    if (!piece_covers_cell(next, cell))
    {
      draw_cell(cell.col, cell.row, LCD_COLOR_BLACK);
    }
  }

  active_piece = *next;
  draw_piece(&active_piece);
}

static void rotate_piece(void)
{
  if (active_piece.type == PIECE_O)
  {
    return;
  }

  Piece rotated = active_piece;
  int last = shapes[rotated.type].rotation_box - 1;
  for (int i = 0; i < PIECE_CELL_COUNT; ++i)
  {
    Cell offset = active_piece.offsets[i];
    rotated.offsets[i] = (Cell){last - offset.row, offset.col};
  }

  if (can_place_piece(&rotated))
  {
    move_piece(&rotated);
  }
}

static void end_game(const char *message)
{
  game_over = 1;
  stop_sound();
  BSP_LCD_SetBackColor(LCD_COLOR_BLACK);
  BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
  BSP_LCD_DisplayStringAt(0, GAME_OVER_Y, (uint8_t *)message, CENTER_MODE);
  BSP_LCD_DisplayStringAt(0, RESTART_HINT_Y, (uint8_t *)"PD2: PLAY AGAIN", CENTER_MODE);
}

static void spawn_piece(uint8_t type)
{
  Piece spawned = { .origin = {SPAWN_COL, SPAWN_ROW}, .type = type };
  for (int i = 0; i < PIECE_CELL_COUNT; ++i)
  {
    spawned.offsets[i] = shapes[type].offsets[i];
  }

  if (!can_place_piece(&spawned))
  {
    end_game("GAME OVER");
    play_sound(game_over_sound);
    return;
  }

  active_piece = spawned;
  draw_piece(&active_piece);
}

static int random_index(uint32_t count, uint32_t *index)
{
  /* Drop the extra values from the 32-bit range to avoid modulo bias. */
  uint32_t minimum = (UINT32_MAX - count + 1U) % count;
  for (int attempt = 0; attempt < RNG_SAMPLE_LIMIT; ++attempt)
  {
    uint32_t sample;
    if (HAL_RNG_GenerateRandomNumber(&hrng, &sample) != HAL_OK ||
        __HAL_RNG_GET_FLAG(&hrng, RNG_FLAG_CECS) ||
        __HAL_RNG_GET_FLAG(&hrng, RNG_FLAG_SECS))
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

static void spawn_next_piece(void)
{
  if (next_piece_index == PIECE_TYPE_COUNT && !refill_piece_bag())
  {
    end_game("RNG ERROR");
    return;
  }

  spawn_piece(piece_bag[next_piece_index++]);
}

static void start_game(void)
{
  stop_sound();
  memset(settled_cells, 0, sizeof(settled_cells));
  score = 0;
  game_over = 0;
  next_piece_index = PIECE_TYPE_COUNT;
  draw_board();
  draw_score();
  spawn_next_piece();
  last_drop_at = HAL_GetTick();
}

static unsigned int clear_full_rows(void)
{
  int write_row = BOARD_ROWS - 1;
  for (int row = BOARD_ROWS - 1; row >= 0; --row)
  {
    int col = 0;
    while (col < BOARD_COLS && settled_cells[row][col] != 0)
    {
      ++col;
    }
    if (col == BOARD_COLS)
    {
      continue;
    }

    if (write_row != row)
    {
      memcpy(settled_cells[write_row], settled_cells[row], sizeof(settled_cells[row]));
    }
    --write_row;
  }

  unsigned int cleared = write_row + 1;
  memset(settled_cells, 0, cleared * sizeof(settled_cells[0]));
  return cleared;
}

static void lock_piece(void)
{
  for (int i = 0; i < PIECE_CELL_COUNT; ++i)
  {
    Cell cell = piece_cell(&active_piece, i);
    settled_cells[cell.row][cell.col] = active_piece.type + 1;
  }

  unsigned int cleared = clear_full_rows();
  if (cleared > 0)
  {
    score += cleared * POINTS_PER_ROW;
    draw_settled_cells();
    draw_score();
  }

  spawn_next_piece();
  if (game_over)
  {
    return;
  }
  if (cleared > 0)
  {
    play_sound(clear_sound);
  }
  else if (buzzer_note == NULL)
  {
    play_sound(lock_sound);
  }
}

static void update_game(void)
{
  uint32_t now = HAL_GetTick();
  update_sound(now);
  int left = button_pressed(&left_button, now);
  int right = button_pressed(&right_button, now);
  int rotate = button_pressed(&rotate_button, now);
  button_pressed(&drop_button, now);
  int restart = button_pressed(&restart_button, now);

  if (game_over)
  {
    if (restart)
    {
      start_game();
    }
    return;
  }

  uint32_t drop_interval = drop_button.stable_level == GPIO_PIN_RESET
                         ? FAST_DROP_INTERVAL_MS : DROP_INTERVAL_MS;

  if (left != right)
  {
    Piece shifted = active_piece;
    shifted.origin.col += right - left;
    if (can_place_piece(&shifted))
    {
      move_piece(&shifted);
    }
  }

  if (rotate)
  {
    rotate_piece();
  }

  if (now - last_drop_at < drop_interval)
  {
    return;
  }

  last_drop_at = now;
  Piece lowered = active_piece;
  ++lowered.origin.row;
  if (can_place_piece(&lowered))
  {
    move_piece(&lowered);
  }
  else
  {
    lock_piece();
  }
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_RNG_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */
  if (BSP_LCD_Init() != LCD_OK)
  {
    Error_Handler();
  }

  BSP_LCD_LayerDefaultInit(0, LCD_FRAME_BUFFER);
  BSP_LCD_SelectLayer(0);
  BSP_LCD_SetFont(&Font16);
  init_buzzer();
  start_game();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    update_game();
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 192;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief RNG Initialization Function
  * @param None
  * @retval None
  */
static void MX_RNG_Init(void)
{

  /* USER CODE BEGIN RNG_Init 0 */

  /* USER CODE END RNG_Init 0 */

  /* USER CODE BEGIN RNG_Init 1 */

  /* USER CODE END RNG_Init 1 */
  hrng.Instance = RNG;
  if (HAL_RNG_Init(&hrng) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN RNG_Init 2 */

  /* USER CODE END RNG_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 89;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 499;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */
  HAL_TIM_MspPostInit(&htim2);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pins : PE2 PE3 PE4 PE5 */
  GPIO_InitStruct.Pin = GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /*Configure GPIO pin : PD2 */
  GPIO_InitStruct.Pin = GPIO_PIN_2;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
