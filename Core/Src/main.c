/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Simple Math Game
  ******************************************************************************
  * @attention
  *
  * This game presents the user with a math question. It is played over the serial interface.
  * The user can reset the game with the on-board reset button of the NUCLEO board.
  * Baud Rate = 115200
  *
  * Copyright (c) 2023 STMicroelectronics.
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
#include <string.h>



/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
#define GRID_SIZE 5
#define NECTAR_X 2
#define NECTAR_Y 4

typedef struct {
    int8_t x;
    int8_t y;
} Player;

typedef enum {
    GAME_OUTCOME_NONE = 0,
    GAME_OUTCOME_WIN,
    GAME_OUTCOME_LOSS
} GameOutcome;


/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart2;
DMA_HandleTypeDef hdma_usart2_rx;
DMA_HandleTypeDef hdma_usart2_tx;

/* USER CODE BEGIN PV */
uint8_t nectarObtained = 0; //needs to be a global variable for easy access
static GameOutcome gameOutcome = GAME_OUTCOME_NONE;
static uint8_t isHard = 0;
static uint8_t moveCount = 0;
static uint8_t birdTriggered = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_DMA_Init(void);
/* USER CODE BEGIN PFP */
extern int8_t asm_calc_distance(const Player *player);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
volatile uint8_t dataAvail = 0;
char rx_buff[1];
static const uint8_t MenuMsg[] =
	"\r\n    __  ____ ______   ___ ____  ____ ____ _     _      ____ ____  \r\n"
	"   /  ]/    |      | /  _|    \\|    |    | |   | |    /    |    \\  \r\n"
	"  /  /|  o  |      |/  [_|  D  |  o  |  || |   | |   |  o  |  D  ) \r\n"
	" /  / |     |_|  |_|    _|    /|   _/|  || |___| |___|     |    /  \r\n"
	"/   \\_|  _  | |  | |   [_|    \\|  |  |  ||     |     |  _  |    \\  \r\n"
	"\\     |  |  | |  | |     |  .  |  |  |  ||     |     |  |  |  .  \\ \r\n"
	" \\____|__|__| |__| |_____|__|\\_|__| |____|_____|_____|__|__|__|\\_| \r\n"
	"    Welcome to CATERPILLAR, a game about becoming a butterfly. \r\n"
    "     Find the nectar you need to grow, outwit your enemies, \r\n"
	"           and make it to the top of the tree.\r\n"
	"[P] Play Easy\r\n"
	"[H] Play Hard\r\n"
	"[X] Exit\r\n"
	"Select an option: ";
const uint8_t Goodbye[] = "\r\nSee you later! You can restart the game by pressing the reset button.\r\n";
const uint8_t ControlsMsg[] = "Move with W/A/S/D (or X to exit): \r\n";
static const char InvalidMenuMsg[] = "\r\nInvalid option. Enter P to play or X to exit.\r\n";
const uint8_t InvalidMoveMsg[] = "\r\nInvalid key. Use W, A, S, D, or Q.\r\n";

static const char SpiderIntro[] = "\r\nRight as you're getting ready to settle down and start spinning your cocoon, a spider appears!\r\n"
		"              ( \r\n"
		"               ) \r\n"
		"              ( \r\n"
		"        /\\  .-\"\"\"-.  /\\ \r\n"
		"       //\\\\/  ,,,  \\//\\\\ \r\n"
		"       |/\\| ,;;;;;, |/\\| \r\n"
		"       //\\\\\\;-\"\"\"-;///\\\\\\ \r\n"
		"      //  \\/   .   \\/  \\\\ \r\n"
		"     (| ,-_| \\ | / |_-, |) \r\n"
		"       //`__\\.-.-./__`\\\\ \r\n"
		"      // /.-(() ())-.\\ \\\\ \r\n"
		"     (\\ |)   '---'   (| /) \r\n"
		"      ` (|           |) ` \r\n"
		"        \\)           (/ \r\n"
		"You suddenly realize you can't move your body. You look around in a panic, and you suddenly realize - \r\n"
		"'You're caught in my web, silly. Now give me one reason not to eat you...' The spider says wickedly. \r\n"
		"1. Tell the spider you still need time to grow \r\n"
		"2. Struggle out of the web \r\n";
static const char SpiderChoice1Msg[] = "\r\nYou tell the spider that there's barely any meat on you, and that there'll be more to eat when you grow more.\r\n"
			"The spider thinks for a moment, then says, 'You're right... you do look like you haven't had quite enough nectar yet.' \r\n"
			"'I suppose I'll come back when you've had more...' It says thoughtfully as it slinks away. \r\n";
static const char SpiderChoice2Msg[] = "\r\n You try to squirm out of the web, but every movement just constricts you more. \r\n"
			"'Now,now,' the spider says, chuckling. 'We won't be having any of that here, will we?' \r\n"
			"'Matter of fact, I'm hungry already!' It leaps forward and sinks its fangs into you. \r\n";
static const char SpiderInvalidChoiceMsg[] = "\r\nInvalid choice. Enter 1 or 2.\r\n";

static const char BirdIntro[] =
    "\r\nAs soon as you crawl out onto the leaf, a shadow sweeps across the branch—a hungry bird swoops down!\r\n"
		"\r\n"
		    "     _\\|      __     |/_\r\n"
		    "   _-  \\_   _/\"->   _/  -_\r\n"
		    "   -_    `-'\\(   )\\'-'    -_\r\n"
		    "    `=.__.=-(   )-=.__.='\r\n"
		    "            |/\\-/|\r\n"
		    "            Y   Y\r\n"
    "Its sharp beak snaps toward you! How do you react?\r\n"
    "1. Drop off the leaf onto a lower twig\r\n"
    "2. Freeze in place and hope it doesn't see you\r\n";

static const char BirdChoice1Msg[] =
    "\r\nYou curl up and drop onto a lower twig just as the bird's beak snaps shut above you!\r\n"
    "Startled, the bird flies off into the canopy. You're safe—for now.\r\n";

static const char BirdChoice2Msg[] =
    "\r\nYou freeze, but your bright green body stands out against the bark.\r\n"
    "The bird spots you immediately and scoops you up in its beak!\r\n";

static const char BirdInvalidChoiceMsg[] = "\r\nInvalid choice. Enter 1 or 2.\r\n";

static const char WinScreen[] = "\r\nYou win! \r\n"
		" //\\         /\\\\ \r\n"
		"|| * \\ . . / * || \r\n"
		" \\\\____\\X/____// \r\n"
		"  / *  /O\\  * \\ \r\n"
		"  \\__/  \"  \\__/ \r\n"
		"You successfully become a beautiful butterfly! Congratulations! \r\n";

static const char LossScreen[] =
    "\r\nGame over! \r\n"
    "Your journey as a caterpillar has come to an end.\r\n";


static void uart_puts(const char *s) {
    HAL_UART_Transmit(&huart2, (uint8_t *)s, (uint16_t)strlen(s), HAL_MAX_DELAY);
}

static void uart_putc(char c) {
    HAL_UART_Transmit(&huart2, (uint8_t *)&c, 1, HAL_MAX_DELAY);
}

static void render_grid(const Player *player) {
    char line[32];
    uart_puts("\r\n+---------+\r\n");

    for (int8_t row = 0; row < GRID_SIZE; row++) {
        int idx = 0;
        line[idx++] = '|';
        for (int8_t col = 0; col < GRID_SIZE; col++) {
            if (row == player->y && col == player->x) {
                line[idx++] = 'C';
            } else if (col == 4 && row == 0) {
                line[idx++] = 'X';
            } else {
                line[idx++] = '.';
            }

            if (col < GRID_SIZE - 1) {
                line[idx++] = ' ';
            }
        }
        line[idx++] = '|';
        line[idx++] = '\r';
        line[idx++] = '\n';
        line[idx] = '\0';
        uart_puts(line);
    }

    uart_puts("+---------+\r\n");
    uart_puts(ControlsMsg); //tells you to use wasd to move
}

static int handle_movement(Player *player, char cmd) {
    switch (cmd) {
        case 'w':
        case 'W':
            if (player->y > 0) player->y--;
            break;
        case 's':
        case 'S':
            if (player->y < GRID_SIZE - 1) player->y++;
            break;
        case 'a':
        case 'A':
            if (player->x > 0) player->x--;
            break;
        case 'd':
        case 'D':
            if (player->x < GRID_SIZE - 1) player->x++;
            break;
        case 'x':
        case 'X':
            return 0;
        default:
            uart_puts(InvalidMoveMsg);
            break;
    }
    return 1;
}

static uint8_t bird_event(void) {
    uart_puts(BirdIntro);

    while (1) {
        if (dataAvail) {
            char cmd = rx_buff[0];
            dataAvail = 0;

            if (cmd == '\r' || cmd == '\n') {
                continue;
            }

            uart_putc(cmd);

            switch (cmd) {
                case '1':
                    uart_puts(BirdChoice1Msg);
                    return 1; //escape

                case '2':
                    uart_puts(BirdChoice2Msg);
                    gameOutcome = GAME_OUTCOME_LOSS;
                    return 0; //loss

                default:
                    uart_puts(BirdInvalidChoiceMsg);
                    break;
            }
        }
    }
}

static uint8_t spider_event(void) {
    uart_puts(SpiderIntro);

    while (1) {
        if (dataAvail) {
            char cmd = rx_buff[0];
            dataAvail = 0;

            if (cmd == '\r' || cmd == '\n') {
                continue;
            }

            uart_putc(cmd);

            switch (cmd) {
                case '1':
                    uart_puts(SpiderChoice1Msg);
                    gameOutcome = GAME_OUTCOME_WIN;
                    return 0;

                case '2':
                    uart_puts(SpiderChoice2Msg);
                    gameOutcome = GAME_OUTCOME_LOSS;
                    return 0;

                default:
                    uart_puts(SpiderInvalidChoiceMsg);
                    break;
            }
        }
    }
}

static uint8_t check_grid_events(Player *player) {
    if (!nectarObtained && player->x == 4 && player->y == 0) {
        uart_puts("\r\nYou aren't well-fed enough to become a butterfly yet.\r\n"
        		  "\r\nCome back when you have nectar.\r\n");
    }
    else if (nectarObtained && player->x == 4 && player->y == 0) {
    	spider_event();
    	return 1;
    }
    else if (!nectarObtained && player->x == 2 && player->y == 4) {
    	uart_puts("\r\nYou found the nectar! You can now proceed to the ending.\r\n");
    	nectarObtained = 1;
    }
    else if (nectarObtained && player->x == 2 && player->y == 4) {
    	uart_puts("\r\nYou already found the hidden nectar. There is nothing left here. \r\n");
    }
    return 0;
}

static int8_t calc_distance_to_target(const Player *player) {
	return asm_calc_distance(player);
}

static void uart_put_uint(uint8_t val) {
    if (val >= 10) {
        uart_putc((char)('0' + (val / 10)));
    }
    uart_putc((char)('0' + (val % 10)));
}

static void report_distance_progress(const Player *player, int8_t *prev_dist) {
    int8_t curr_dist = calc_distance_to_target(player);

    if (curr_dist < *prev_dist) {
        uart_puts("\r\nCloser to nectar! \r\n");
    } else if (curr_dist > *prev_dist) {
        uart_puts("\r\nFurther from nectar... \r\n");
    } else {
        uart_puts("\r\nSame distance from nectar. \r\n");
    }

    if (!isHard) {
    	uart_puts("Distance: ");
    	uart_put_uint((uint8_t)curr_dist);
    }

    uart_puts("\r\n");
    *prev_dist = curr_dist;
}

static void init_player(Player *player) {
    player->x = 0;
    player->y = 0;
    nectarObtained = 0;
    moveCount = 0;
    birdTriggered = 0;
}


/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */
  Player player;
  uint8_t menuPrinted = 0;
  uint8_t inGame = 0;
  uint8_t gridDrawn = 0;
  uint8_t exitRequested = 0;
  uint8_t prevDist = 0;

  /* USER CODE END 1 */

  HAL_Init();
  /* USER CODE BEGIN Init */
  /* USER CODE END Init */

  SystemClock_Config();
  /* USER CODE BEGIN SysInit */
  /* USER CODE END SysInit */

  MX_GPIO_Init();
  MX_USART2_UART_Init();
  MX_DMA_Init();

  /* USER CODE BEGIN 2 */
  init_player(&player);
  prevDist = calc_distance_to_target(&player);
  HAL_UART_Receive_IT(&huart2, (uint8_t *)rx_buff, 1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (gameOutcome == GAME_OUTCOME_NONE)
  {
    if (!inGame) {
      if (!menuPrinted) {
        uart_puts(MenuMsg);
        menuPrinted = 1;
      }

      if (dataAvail) {
        char cmd = rx_buff[0];
        dataAvail = 0;

        if (cmd == '\r' || cmd == '\n') {
          continue;
        }

        uart_putc(cmd);
        if (cmd == 'p' || cmd == 'P') {
          isHard = 0;
          init_player(&player);
          prevDist = calc_distance_to_target(&player);
          if (!bird_event()) {
        	  break; /* Caught by bird -> exits loop and displays LossScreen */
          }
          inGame = 1;
          gridDrawn = 0;
        } else if (cmd == 'h' || cmd == 'H') {
          isHard = 1;
          init_player(&player);
          prevDist = calc_distance_to_target(&player);
          if (!bird_event()) {
        	  break; /* Caught by bird -> exits loop and displays LossScreen */
          }
          inGame = 1;
          gridDrawn = 0;
        } else if (cmd == 'x' || cmd == 'X') {
          exitRequested = 1;
          break;
        } else {
          uart_puts(InvalidMenuMsg);
          menuPrinted = 0;
        }
      }
    } else {
      if (!gridDrawn) {
        render_grid(&player);
        gridDrawn = 1;
      }

      if (dataAvail) {
        char cmd = rx_buff[0];
        dataAvail = 0;

        if (cmd == '\r' || cmd == '\n') {
          continue;
        }

        int8_t prev_x = player.x; //track prev position of player
        int8_t prev_y = player.y;

        uart_putc(cmd);
        if (!handle_movement(&player, cmd)) {
          exitRequested = 1;
          break;
        }

        render_grid(&player);

        if (player.x != prev_x || player.y != prev_y) { //only triggers event when player moves ONTO square
        	check_grid_events(&player);
        	if (!nectarObtained) {
        		report_distance_progress(&player, &prevDist);
        	}

                }
      }
    }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */

  if (gameOutcome == GAME_OUTCOME_WIN) {
      uart_puts(WinScreen);
    } else if (gameOutcome == GAME_OUTCOME_LOSS) {
      uart_puts(LossScreen);
    } else if (exitRequested) {
      uart_puts(Goodbye);
    }

  while (1) {
  }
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
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }
  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 10;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel6_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel6_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel6_IRQn);
  /* DMA1_Channel7_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel7_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel7_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LD2_Pin */
  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

}

/* USER CODE BEGIN 4 */
/* If UART2 has received a byte from the user terminal this function
 * will be called.
 * dataAvail is used to indicate that the rx_buff has received new data and can be checked.
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  HAL_UART_Receive_IT(&huart2, rx_buff, 1); //You need to toggle a breakpoint on this line!
  dataAvail=1;
}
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

#ifdef  USE_FULL_ASSERT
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

