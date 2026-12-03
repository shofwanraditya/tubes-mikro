/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Snake Game STM32F411CEU6 (OLED SSD1306 + 4 Button + Buzzer)
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ssd1306.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum {
    DIR_UP = 0,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT
} Direction_t;

typedef enum {
    STATE_START = 0,
    STATE_PLAYING,
    STATE_GAMEOVER
} GameState_t;

typedef struct {
    int8_t x;
    int8_t y;
} Point_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* Definisi Pin Sesuai Skematik */
#define BTN_UP_PORT     GPIOB
#define BTN_UP_PIN      GPIO_PIN_12

#define BTN_DOWN_PORT   GPIOB
#define BTN_DOWN_PIN    GPIO_PIN_13

#define BTN_LEFT_PORT   GPIOB
#define BTN_LEFT_PIN    GPIO_PIN_14

#define BTN_RIGHT_PORT  GPIOB
#define BTN_RIGHT_PIN   GPIO_PIN_15

#define BUZZER_PORT     GPIOA
#define BUZZER_PIN      GPIO_PIN_8

/* Parameter Arena Permainan (1 sel = 4x4 piksel) */
#define CELL_SIZE       4
#define ARENA_Y_OFFSET  12   // Baris 0..11 dipakai untuk tulisan SCORE
#define GRID_COLS       (128 / CELL_SIZE)                   // 32 kolom (0..31)
#define GRID_ROWS       ((64 - ARENA_Y_OFFSET) / CELL_SIZE) // 13 baris (0..12)
#define MAX_SNAKE_LEN   200
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

/* USER CODE BEGIN PV */
Point_t snake[MAX_SNAKE_LEN];
uint16_t snake_len = 3;
Direction_t current_dir = DIR_RIGHT;
Direction_t next_dir = DIR_RIGHT;
Point_t food;

uint16_t score = 0;
uint16_t high_score = 0;
uint32_t move_interval_ms = 160;
uint32_t last_move_tick = 0;
GameState_t game_state = STATE_START;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
/* USER CODE BEGIN PFP */
void DWT_Init(void);
void Delay_us(uint32_t us);
void Buzzer_Tone(uint16_t freq_hz, uint16_t duration_ms);
void Sound_Eat(void);
void Sound_GameOver(void);

bool Is_AnyButtonPressed(void);
void Read_DirectionInput(void);
void Snake_SpawnFood(void);
void Snake_ResetGame(void);
void Snake_Update(void);
void Snake_Render(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* Inisialisasi DWT untuk delay mikrodetik akurat (nada buzzer pasif) */
void DWT_Init(void) {
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

void Delay_us(uint32_t us) {
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = us * (SystemCoreClock / 1000000U);
    while ((DWT->CYCCNT - start) < ticks);
}

/* Menghasilkan gelombang kotak untuk buzzer pasif pada PA8 */
void Buzzer_Tone(uint16_t freq_hz, uint16_t duration_ms) {
    if (freq_hz == 0) {
        HAL_Delay(duration_ms);
        return;
    }
    uint32_t half_period_us = 500000U / freq_hz;
    uint32_t cycles = ((uint32_t)freq_hz * duration_ms) / 1000U;

    for (uint32_t i = 0; i < cycles; i++) {
        HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_SET);
        Delay_us(half_period_us);
        HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
        Delay_us(half_period_us);
    }
    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
}

/* Suara saat ular makan: 2 nada tinggi naik cepat */
void Sound_Eat(void) {
	Buzzer_Tone(2200, 90);
	Buzzer_Tone(2800, 120);
}

/* Suara saat ular mati: 3 nada rendah turun panjang */
void Sound_GameOver(void) {
    Buzzer_Tone(1900, 180);
    HAL_Delay(25);
    Buzzer_Tone(1450, 180);
    HAL_Delay(25);
    Buzzer_Tone(1050, 380);
}

bool Is_AnyButtonPressed(void) {
    return (HAL_GPIO_ReadPin(BTN_UP_PORT, BTN_UP_PIN) == GPIO_PIN_RESET) ||
           (HAL_GPIO_ReadPin(BTN_DOWN_PORT, BTN_DOWN_PIN) == GPIO_PIN_RESET) ||
           (HAL_GPIO_ReadPin(BTN_LEFT_PORT, BTN_LEFT_PIN) == GPIO_PIN_RESET) ||
           (HAL_GPIO_ReadPin(BTN_RIGHT_PORT, BTN_RIGHT_PIN) == GPIO_PIN_RESET);
}

/* Pembacaan tombol aktif-LOW dengan proteksi anti-balik arah 180 derajat */
void Read_DirectionInput(void) {
    if (HAL_GPIO_ReadPin(BTN_UP_PORT, BTN_UP_PIN) == GPIO_PIN_RESET) {
        if (current_dir != DIR_DOWN) next_dir = DIR_UP;
    } else if (HAL_GPIO_ReadPin(BTN_DOWN_PORT, BTN_DOWN_PIN) == GPIO_PIN_RESET) {
        if (current_dir != DIR_UP) next_dir = DIR_DOWN;
    } else if (HAL_GPIO_ReadPin(BTN_LEFT_PORT, BTN_LEFT_PIN) == GPIO_PIN_RESET) {
        if (current_dir != DIR_RIGHT) next_dir = DIR_LEFT;
    } else if (HAL_GPIO_ReadPin(BTN_RIGHT_PORT, BTN_RIGHT_PIN) == GPIO_PIN_RESET) {
        if (current_dir != DIR_LEFT) next_dir = DIR_RIGHT;
    }
}

void Snake_SpawnFood(void) {
    bool valid = false;
    uint16_t attempts = 0;

    while (!valid && attempts < 300) {
        attempts++;
        food.x = (rand() % (GRID_COLS - 2)) + 1;
        food.y = (rand() % (GRID_ROWS - 2)) + 1;

        valid = true;
        for (uint16_t i = 0; i < snake_len; i++) {
            if (snake[i].x == food.x && snake[i].y == food.y) {
                valid = false;
                break;
            }
        }
    }
}

void Snake_ResetGame(void) {
    srand(HAL_GetTick());

    snake_len = 3;
    snake[0].x = 10; snake[0].y = 6;
    snake[1].x = 9;  snake[1].y = 6;
    snake[2].x = 8;  snake[2].y = 6;

    current_dir = DIR_RIGHT;
    next_dir = DIR_RIGHT;
    score = 0;
    move_interval_ms = 160;
    last_move_tick = HAL_GetTick();

    Snake_SpawnFood();
}

void Snake_Update(void) {
    current_dir = next_dir;

    Point_t new_head = snake[0];
    switch (current_dir) {
        case DIR_UP:    new_head.y--; break;
        case DIR_DOWN:  new_head.y++; break;
        case DIR_LEFT:  new_head.x--; break;
        case DIR_RIGHT: new_head.x++; break;
    }

    /* Cek tabrakan dinding arena (batas pinggir 1 sel dipakai bingkai) */
    if (new_head.x <= 0 || new_head.x >= (GRID_COLS - 1) ||
        new_head.y <= 0 || new_head.y >= (GRID_ROWS - 1)) {
        if (score > high_score) high_score = score;
        game_state = STATE_GAMEOVER;
        Sound_GameOver();
        return;
    }

    /* Cek tabrakan tubuh sendiri */
    for (uint16_t i = 0; i < snake_len; i++) {
        if (snake[i].x == new_head.x && snake[i].y == new_head.y) {
            if (score > high_score) high_score = score;
            game_state = STATE_GAMEOVER;
            Sound_GameOver();
            return;
        }
    }

    /* Cek apakah ularnya makan */
    bool ate_food = (new_head.x == food.x && new_head.y == food.y);

    if (ate_food) {
        if (snake_len < MAX_SNAKE_LEN) {
            snake_len++;
        }
        score += 10;
        if (move_interval_ms > 65) {
            move_interval_ms -= 4; // Makin cepat setiap makan
        }
    }

    /* Geser segmen tubuh ular */
    for (int16_t i = snake_len - 1; i > 0; i--) {
        snake[i] = snake[i - 1];
    }
    snake[0] = new_head;

    if (ate_food) {
        Sound_Eat();
        Snake_SpawnFood();
    }
}

void Snake_Render(void) {
    char buf[24];
    SSD1306_Clear();

    if (game_state == STATE_START) {
        SSD1306_DrawRect(0, 0, 128, 64, true);
        SSD1306_DrawString(31, 14, "SNAKE GAME", true);
        SSD1306_DrawString(16, 30, "STM32F411 BLACKPILL", true);
        SSD1306_DrawString(13, 46, "TEKAN TOMBOL MULAI", true);
        SSD1306_UpdateScreen();
        return;
    }

    /* Header Skor */
    snprintf(buf, sizeof(buf), "SCORE:%u", score);
    SSD1306_DrawString(2, 2, buf, true);

    snprintf(buf, sizeof(buf), "HI:%u", high_score);
    SSD1306_DrawString(78, 2, buf, true);

    /* Bingkai arena games */
    SSD1306_DrawRect(0, ARENA_Y_OFFSET, 128, 64 - ARENA_Y_OFFSET, true);

    if (game_state == STATE_GAMEOVER) {
        SSD1306_DrawString(37, 24, "GAME OVER", true);
        snprintf(buf, sizeof(buf), "SKOR AKHIR: %u", score);
        SSD1306_DrawString(22, 36, buf, true);
        SSD1306_DrawString(13, 48, "TEKAN TOMBOL ULANG", true);
        SSD1306_UpdateScreen();
        return;
    }

    /* Gambar Makanan (kotak berlubang tengah agar beda dengan ular) */
    uint8_t fx = food.x * CELL_SIZE;
    uint8_t fy = ARENA_Y_OFFSET + (food.y * CELL_SIZE);
    SSD1306_DrawRect(fx, fy, CELL_SIZE, CELL_SIZE, true);

    /* Gambar Ular */
    for (uint16_t i = 0; i < snake_len; i++) {
        uint8_t sx = snake[i].x * CELL_SIZE;
        uint8_t sy = ARENA_Y_OFFSET + (snake[i].y * CELL_SIZE);
        if (i == 0) {
            SSD1306_FillRect(sx, sy, CELL_SIZE, CELL_SIZE, true); // Kepala penuh
        } else {
            SSD1306_FillRect(sx, sy, CELL_SIZE - 1, CELL_SIZE - 1, true); // Segmen berjarak 1px
        }
    }

    SSD1306_UpdateScreen();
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
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();

  /* USER CODE BEGIN 2 */
  DWT_Init();
  HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
  SSD1306_Init();
  Snake_Render();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    if (game_state == STATE_START) {
        if (Is_AnyButtonPressed()) {
            HAL_Delay(150); // Debounce awal
            Snake_ResetGame();
            game_state = STATE_PLAYING;
            Snake_Render();
        }
    }
    else if (game_state == STATE_PLAYING) {
        /* Baca tombol terus-menerus agar responsif */
        Read_DirectionInput();

        if ((HAL_GetTick() - last_move_tick) >= move_interval_ms) {
            last_move_tick = HAL_GetTick();
            Snake_Update();
            Snake_Render();
        }
    }
    else if (game_state == STATE_GAMEOVER) {
        if (Is_AnyButtonPressed()) {
            HAL_Delay(200); // Debounce sebelum restart
            Snake_ResetGame();
            game_state = STATE_PLAYING;
            Snake_Render();
        }
    }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{
  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 400000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */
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
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*konfigurasi GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);

  /*konfigurasi GPIO pins : PB12 PB13 PB14 PB15 */
  GPIO_InitStruct.Pin = GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*konfigurasi GPIO pin : PA8 */
  GPIO_InitStruct.Pin = GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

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
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
