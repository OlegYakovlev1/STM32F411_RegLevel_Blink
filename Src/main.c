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

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* Базова адреса порту C та вказівник на регістр вихідних даних (ODR) */
//#define GPIOC_BASE      0x40020800
#define GPIOC_ODR       (*((volatile uint32_t *)(GPIOC_BASE + 0x14)))
#define CYCLES_PER_MS  16000U
#define DEBOUNCE_CYCLES  (20U * CYCLES_PER_MS)   // ~20 мс антидребезг

/* Регістри ядра Cortex-M4 для лічильника тактів (DWT) */
#define DEMCR           (*((volatile uint32_t *)0xE000EDFC)) // Дозвіл використання трасування
#define DWT_CTRL        (*((volatile uint32_t *)0xE0001000)) // Керування модулем DWT
#define DWT_CYCCNT      (*((volatile uint32_t *)0xE0001004)) // Лічильник тактів процесора

/* Регістри порту A (кнопка KEY на PA0) через прямий доступ */
#define GPIOA_MODER  (*((volatile uint32_t *)(GPIOA_BASE + 0x00))) // Режим виводів
#define GPIOA_PUPDR  (*((volatile uint32_t *)(GPIOA_BASE + 0x0C))) // Підтяжка pull-up/down
#define GPIOA_IDR    (*((volatile uint32_t *)(GPIOA_BASE + 0x10))) // Вхідні дані (читання)
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
volatile uint32_t blink_counter = 0;
volatile uint8_t period_index = 0;                    // поточний елемент масиву

/* Набір періодів миготіння в мілісекундах (перемикаються кнопкою) */
const uint16_t blink_periods_ms[] = {500, 250, 125, 1000};
uint32_t blink_period_cycles = 500U * CYCLES_PER_MS;  // старт: 500 мс

/* Змінна для зберігання попереднього значення лічильника тактів */
uint32_t previous_cycles = 0;

/* Попередній стан кнопки */
uint8_t button_prev = 1;
uint32_t last_press_cycles = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
  /* USER CODE BEGIN 2 */

  /* PA0 (кнопка KEY) як вхід з підтяжкою вгору — прямий доступ до регістрів */
  GPIOA_MODER &= ~(3U << (0 * 2));   // біти [1:0] = 00 → вхід
  GPIOA_PUPDR &= ~(3U << (0 * 2));   // спершу очистити біти [1:0]
  GPIOA_PUPDR |=  (1U << (0 * 2));   // потім поставити 01 → pull-up

    // 1. Дозволяємо доступ до блоку DWT (встановлюємо 24-й біт)
    DEMCR |= (1 << 24);

    // 2. Обнуляємо лічильник
    DWT_CYCCNT = 0;

    // 3. Запускаємо лічильник тактів (встановлюємо 0-й біт)
    DWT_CTRL |= (1 << 0);
    /* USER CODE END 2 */

    /* Infinite loop */
      /* USER CODE BEGIN WHILE */
      while (1)
      {
        /* USER CODE END WHILE */

        /* USER CODE BEGIN 3 */

          // Зчитуємо поточну кількість тактів процесора
          uint32_t current_cycles = DWT_CYCCNT;

		  /* --- Обробка кнопки KEY на PA0 --- */

		  // 1. Читаємо поточний стан кнопки: біт 0 регістра IDR
		  uint8_t button_now = (GPIOA_IDR & (1U << 0)) ? 1 : 0;

		  // 2. Ловимо момент НАТИСКАННЯ: перехід 1 -> 0 (відпущена -> натиснута)
		  if (button_prev == 1 && button_now == 0) {

			  // 3. Антидребезг: приймаємо натискання, лише якщо від минулого минуло >= 20 мс
			  if (current_cycles - last_press_cycles >= DEBOUNCE_CYCLES) {
				  last_press_cycles = current_cycles;

				  // 4. Перемикаємо період на наступний по колу
				  period_index = (period_index + 1) % (sizeof(blink_periods_ms) / sizeof(blink_periods_ms[0]));
				  blink_period_cycles = (uint32_t)blink_periods_ms[period_index] * CYCLES_PER_MS;
			  }
		  }

		  // 5. Запам'ятовуємо стан для наступної ітерації
		  button_prev = button_now;

        // Перевіряємо, чи пройшло 8 000 000 тактів (500 мс при 16 МГц)
        if (current_cycles - previous_cycles >= blink_period_cycles) {

            // Оновлюємо мітку для наступного циклу
            previous_cycles = current_cycles;

            // Перемикаємо світлодіод
            GPIOC_ODR ^= (1 << 13);

            // Збільшуємо каунтер для дебагу
            blink_counter++;
        }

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
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);

  /*Configure GPIO pin : PC13 */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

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
