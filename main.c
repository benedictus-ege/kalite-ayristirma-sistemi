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
#include <stdlib.h>
#include <string.h>
#include <math.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define UART_TX_BUF_SIZE 64
#define UART_RX_BUF_SIZE 64
#define SEND_PERIOD_MS   30U

#define THETA1_MIN_DEG   -120.0f
#define THETA1_MAX_DEG    120.0f
#define THETA2_MIN_DEG   -135.0f
#define THETA2_MAX_DEG    135.0f
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
static volatile float theta1_deg = 30.0f;
static volatile float theta2_deg = 45.0f;

static float start_theta1_deg = 30.0f;
static float start_theta2_deg = 45.0f;
static float target_theta1_deg = 30.0f;
static float target_theta2_deg = 45.0f;
static float interp_t = 1.0f;
static float interp_step = 0.025f;

static uint32_t last_tx_tick = 0U;
static char tx_buf[UART_TX_BUF_SIZE];

static uint8_t rx_byte = 0U;
static char rx_line[UART_RX_BUF_SIZE];
static uint8_t rx_idx = 0U;

static volatile uint8_t manual_mode = 0U;
static volatile uint8_t reset_target_req = 1U;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */
static float Random_Float(float min_val, float max_val);
static void Pick_New_Random_Target(void);
static void Send_Angles_USART2(float t1, float t2);
static void Parse_Rx_Command(const char *line);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

static float Random_Float(float min_val, float max_val)
{
  float scale = (float)rand() / (float)RAND_MAX;
  return min_val + scale * (max_val - min_val);
}

static void Pick_New_Random_Target(void)
{
  start_theta1_deg = theta1_deg;
  start_theta2_deg = theta2_deg;
  target_theta1_deg = Random_Float(THETA1_MIN_DEG, THETA1_MAX_DEG);
  target_theta2_deg = Random_Float(THETA2_MIN_DEG, THETA2_MAX_DEG);
  interp_step = Random_Float(0.015f, 0.040f);
  interp_t = 0.0f;
}

static void Send_Angles_USART2(float t1, float t2)
{
  int len = snprintf(tx_buf, sizeof(tx_buf), "%.2f,%.2f\r\n", t1, t2);
  if (len > 0)
  {
    uint16_t ulen = (len < (int)sizeof(tx_buf))
                      ? (uint16_t)len
                      : (uint16_t)(sizeof(tx_buf) - 1U);
    HAL_UART_Transmit(&huart2, (uint8_t *)tx_buf, ulen, 50U);
  }
}

static void Parse_Rx_Command(const char *line)
{
  if (strncmp(line, "AUTO", 4U) == 0)
  {
    manual_mode = 0U;
    reset_target_req = 1U;
    return;
  }

  float in_t1 = 0.0f;
  float in_t2 = 0.0f;
  if (sscanf(line, "%f,%f", &in_t1, &in_t2) == 2)
  {
    theta1_deg = in_t1;
    theta2_deg = in_t2;
    manual_mode = 1U;
  }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART2)
  {
    char ch = (char)rx_byte;
    if (ch == '\n' || ch == '\r')
    {
      if (rx_idx > 0U)
      {
        rx_line[rx_idx] = '\0';
        Parse_Rx_Command(rx_line);
        rx_idx = 0U;
      }
    }
    else if (rx_idx < (UART_RX_BUF_SIZE - 1U))
    {
      rx_line[rx_idx++] = ch;
    }
    else
    {
      rx_idx = 0U;
    }

    HAL_UART_Receive_IT(&huart2, &rx_byte, 1U);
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
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  srand(HAL_GetUIDw0() ^ HAL_GetUIDw1() ^ HAL_GetTick());
  Pick_New_Random_Target();
  reset_target_req = 0U;

  last_tx_tick = HAL_GetTick();
  HAL_NVIC_SetPriority(USART2_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(USART2_IRQn);
  HAL_UART_Receive_IT(&huart2, &rx_byte, 1U);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    uint32_t now = HAL_GetTick();
    if ((now - last_tx_tick) >= SEND_PERIOD_MS)
    {
      last_tx_tick = now;

      if (manual_mode == 0U)
      {
        if (reset_target_req != 0U)
        {
          Pick_New_Random_Target();
          reset_target_req = 0U;
        }

        interp_t += interp_step;
        if (interp_t >= 1.0f)
        {
          theta1_deg = target_theta1_deg;
          theta2_deg = target_theta2_deg;
          Pick_New_Random_Target();
        }
        else
        {
          float smooth = interp_t * interp_t * (3.0f - 2.0f * interp_t);
          theta1_deg = start_theta1_deg + (target_theta1_deg - start_theta1_deg) * smooth;
          theta2_deg = start_theta2_deg + (target_theta2_deg - start_theta2_deg) * smooth;
        }
      }

      Send_Angles_USART2(theta1_deg, theta2_deg);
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
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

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
  huart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart2, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart2, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();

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
