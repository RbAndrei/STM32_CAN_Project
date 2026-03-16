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
#include "stm32g491xx.h"
#include "stm32g4xx.h"
#include "stm32g4xx_hal.h"
#include "stm32g4xx_hal_def.h"
#include "stm32g4xx_hal_fdcan.h"
#include "stm32g4xx_hal_gpio.h"
#include "stm32g4xx_hal_uart.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define BOARD_ID 1

#define SIGNAL_RIGHT_BIT_POS 0
#define SIGNAL_LEFT_BIT_POS 1
#define BRAKE_BIT_POS 2
#define POSITION_BIT_POS 3

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart);
void buttonCallback();
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
FDCAN_HandleTypeDef hfdcan1;

UART_HandleTypeDef hlpuart1;
UART_HandleTypeDef huart4;
DMA_HandleTypeDef hdma_lpuart1_rx;
DMA_HandleTypeDef hdma_lpuart1_tx;
DMA_HandleTypeDef hdma_uart4_rx;
DMA_HandleTypeDef hdma_uart4_tx;

/* USER CODE BEGIN PV */
FDCAN_TxHeaderTypeDef tx_header;
uint8_t tx_data_can[2] = {0, 0};
/* 
tx_data_can[0]
0000 POSLIGHT BRAKELIGHT SIGNALLEFT SIGNALRIGHT
      |        |          |          |
      |        |          |          |_________ 1 -> Signal Right Light On, 0 -> Signal Right Light Off
      |        |          |
      |        |          |_________ 1 -> Signal Left Light On, 0 -> Signal Left Light Off
      |        |
      |        |_________ 1 -> Brake Light On, 0 -> Brake Light Off
      |
      |_________ 1 -> Position/Parking Light On, 0 -> Position/Parking Light Off

                                          
*/

FDCAN_RxHeaderTypeDef rx_header;
uint8_t rx_data_can[2];
uint8_t received_data_can = 0;

uint8_t can_enable = 1;
uint32_t error_code = HAL_OK;

uint8_t rx_data_uart4[16];
uint8_t rx_uart4_len = 0;
uint8_t rx_byte;

uint8_t nex_delim_cnt = 0;

uint8_t received_data_uart4 = 0;

uint8_t tx_data_uart4[32];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_UART4_Init(void);
static void MX_LPUART1_UART_Init(void);
static void MX_FDCAN1_Init(void);
/* USER CODE BEGIN PFP */
static void FDCAN_Config(void);
static void process_Display_Msg();
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
int __io_putchar(char ch) {
  HAL_UART_Transmit(&hlpuart1, (uint8_t *)&ch, 1, 10);
  return ch;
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
  MX_DMA_Init();
  MX_UART4_Init();
  MX_LPUART1_UART_Init();
  MX_FDCAN1_Init();
  /* USER CODE BEGIN 2 */
  FDCAN_Config();

  HAL_UART_Receive_IT(&huart4, rx_data_uart4, 1);

  printf("\n\rFinished initialization!\n");
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  while (1)
  {
    // sprintf(tx_data_uart4, "t0.txt=\"%d\"", nb_sent);
    // uint8_t len = strlen((char*)tx_data_uart4);

    // tx_data_uart4[len++] = 0xFF;
    // tx_data_uart4[len++] = 0xFF;
    // tx_data_uart4[len++] = 0xFF;
    // if(nb_sent == 1) {
    //   nb_sent = 2;
    // }
    // else {
    //   nb_sent = 1;
    // }

    // HAL_UART_Transmit(&huart4, tx_data_uart4, len, HAL_MAX_DELAY);

    if(received_data_uart4)
    {
      process_Display_Msg();
    }

    can_enable = HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_9);

    if(can_enable) {
      FDCAN_ProtocolStatusTypeDef status;
      HAL_FDCAN_GetProtocolStatus(&hfdcan1, &status);

      // printf("\rBoard %d BusOff: %d\n", BOARD_ID, status.BusOff);
      // printf("\rBoard %d ErrorPassive: %d\n", BOARD_ID, status.ErrorPassive);
      // printf("\rBoard %d LastErrorCode: %d\n", BOARD_ID, status.LastErrorCode);
      // printf("\rBoard %d TX FIFO Free level: %lu\n\n", BOARD_ID, HAL_FDCAN_GetTxFifoFreeLevel(&hfdcan1));

      error_code = HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &tx_header, (uint8_t *)tx_data_can);
      if (error_code != HAL_OK){
        printf("\rBoard %d Transmission error!\n\n", BOARD_ID);
        printf("\rBoard %d Error code: 0x%lX\n\n", BOARD_ID, error_code);
      }

      if (received_data_can) {
        received_data_can = 0;
        // printf("\rBoard %d Received message bytes: %d\n\n", BOARD_ID, rx_data_can[0]);
      }

    }
    else {
      // printf("\rCAN Disabled!\n\n");
    }

    HAL_Delay(1000);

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
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV4;
  RCC_OscInitStruct.PLL.PLLN = 85;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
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
  * @brief FDCAN1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_FDCAN1_Init(void)
{

  /* USER CODE BEGIN FDCAN1_Init 0 */

  /* USER CODE END FDCAN1_Init 0 */

  /* USER CODE BEGIN FDCAN1_Init 1 */

  /* USER CODE END FDCAN1_Init 1 */
  hfdcan1.Instance = FDCAN1;
  hfdcan1.Init.ClockDivider = FDCAN_CLOCK_DIV1;
  hfdcan1.Init.FrameFormat = FDCAN_FRAME_CLASSIC;
  hfdcan1.Init.Mode = FDCAN_MODE_NORMAL;
  hfdcan1.Init.AutoRetransmission = DISABLE;
  hfdcan1.Init.TransmitPause = DISABLE;
  hfdcan1.Init.ProtocolException = DISABLE;
  hfdcan1.Init.NominalPrescaler = 17;
  hfdcan1.Init.NominalSyncJumpWidth = 1;
  hfdcan1.Init.NominalTimeSeg1 = 15;
  hfdcan1.Init.NominalTimeSeg2 = 4;
  hfdcan1.Init.DataPrescaler = 1;
  hfdcan1.Init.DataSyncJumpWidth = 1;
  hfdcan1.Init.DataTimeSeg1 = 1;
  hfdcan1.Init.DataTimeSeg2 = 1;
  hfdcan1.Init.StdFiltersNbr = 1;
  hfdcan1.Init.ExtFiltersNbr = 1;
  hfdcan1.Init.TxFifoQueueMode = FDCAN_TX_FIFO_OPERATION;
  if (HAL_FDCAN_Init(&hfdcan1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN FDCAN1_Init 2 */

  /* USER CODE END FDCAN1_Init 2 */

}

/**
  * @brief LPUART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_LPUART1_UART_Init(void)
{

  /* USER CODE BEGIN LPUART1_Init 0 */

  /* USER CODE END LPUART1_Init 0 */

  /* USER CODE BEGIN LPUART1_Init 1 */

  /* USER CODE END LPUART1_Init 1 */
  hlpuart1.Instance = LPUART1;
  hlpuart1.Init.BaudRate = 115200;
  hlpuart1.Init.WordLength = UART_WORDLENGTH_8B;
  hlpuart1.Init.StopBits = UART_STOPBITS_1;
  hlpuart1.Init.Parity = UART_PARITY_NONE;
  hlpuart1.Init.Mode = UART_MODE_TX_RX;
  hlpuart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  hlpuart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  hlpuart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  hlpuart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&hlpuart1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&hlpuart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&hlpuart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&hlpuart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN LPUART1_Init 2 */

  /* USER CODE END LPUART1_Init 2 */

}

/**
  * @brief UART4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_UART4_Init(void)
{

  /* USER CODE BEGIN UART4_Init 0 */

  /* USER CODE END UART4_Init 0 */

  /* USER CODE BEGIN UART4_Init 1 */

  /* USER CODE END UART4_Init 1 */
  huart4.Instance = UART4;
  huart4.Init.BaudRate = 9600;
  huart4.Init.WordLength = UART_WORDLENGTH_8B;
  huart4.Init.StopBits = UART_STOPBITS_1;
  huart4.Init.Parity = UART_PARITY_NONE;
  huart4.Init.Mode = UART_MODE_TX_RX;
  huart4.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart4.Init.OverSampling = UART_OVERSAMPLING_16;
  huart4.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart4.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart4.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart4) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart4, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart4, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart4) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN UART4_Init 2 */

  /* USER CODE END UART4_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMAMUX1_CLK_ENABLE();
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel1_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel1_IRQn);
  /* DMA1_Channel2_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel2_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel2_IRQn);
  /* DMA1_Channel3_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel3_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel3_IRQn);
  /* DMA1_Channel4_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel4_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel4_IRQn);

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
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin : PC9 */
  GPIO_InitStruct.Pin = GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
static void FDCAN_Config(){
  FDCAN_FilterTypeDef filter_config_can1;

  filter_config_can1.IdType = FDCAN_STANDARD_ID;
  filter_config_can1.FilterIndex = 0;
  filter_config_can1.FilterType = FDCAN_FILTER_RANGE;
  filter_config_can1.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
  filter_config_can1.FilterID1 = 0x000;
  filter_config_can1.FilterID2 = 0x7FF;

  if (HAL_FDCAN_ConfigFilter(&hfdcan1, &filter_config_can1) != HAL_OK){
    Error_Handler();
  }

  HAL_FDCAN_ConfigGlobalFilter(&hfdcan1,
    FDCAN_ACCEPT_IN_RX_FIFO0,
    FDCAN_ACCEPT_IN_RX_FIFO0,
    FDCAN_FILTER_REMOTE,
    FDCAN_FILTER_REMOTE);

  if (HAL_FDCAN_ActivateNotification(&hfdcan1, FDCAN_IT_RX_FIFO0_NEW_MESSAGE, 0) != HAL_OK){
    Error_Handler();
  }

  if(HAL_FDCAN_Start(&hfdcan1) != HAL_OK) {
    Error_Handler();
  }

  tx_header.Identifier = 0x6AB;
  tx_header.IdType = FDCAN_STANDARD_ID;
  tx_header.TxFrameType = FDCAN_DATA_FRAME;
  tx_header.DataLength = FDCAN_DLC_BYTES_1;
  tx_header.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
  tx_header.BitRateSwitch = FDCAN_BRS_OFF;
  tx_header.FDFormat = FDCAN_CLASSIC_CAN;
  tx_header.TxEventFifoControl = FDCAN_NO_TX_EVENTS;
  tx_header.MessageMarker = 0;
}

void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs) {
  if((RxFifo0ITs & FDCAN_IT_RX_FIFO0_NEW_MESSAGE) != RESET) {
    if (HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &rx_header, rx_data_can) != HAL_OK) {
      Error_Handler();
    }

    received_data_can = 1;
  }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart){
  if(huart->Instance == UART4)
    {
      rx_data_uart4[rx_uart4_len++] = rx_byte;

      if(rx_byte == 0xFF)
          nex_delim_cnt++;
      else
          nex_delim_cnt = 0;

      if(nex_delim_cnt == 3)
      {
          received_data_uart4 = 1;
          rx_uart4_len -= 3;   // remove terminator
      }

      HAL_UART_Receive_IT(&huart4, &rx_byte, 1);
    }
}

void process_Display_Msg(){
  received_data_uart4 = 0;
  printf("\r");

  switch (rx_data_uart4[1]) {
    case 's': {
      if(rx_data_uart4[2] == 'l' || rx_data_uart4[2] == 'b'){
        if(rx_data_uart4[3] == '1'){
          printf("Left Signal On");
          SET_BIT(tx_data_uart4[0], 1<<SIGNAL_LEFT_BIT_POS);
        }
        else if(rx_data_uart4[3] == '0'){
          printf("Left Signal Off");
          CLEAR_BIT(tx_data_uart4[0], 1<<SIGNAL_LEFT_BIT_POS);
        }
      }
      if(rx_data_uart4[2] == 'r' || rx_data_uart4[2] == 'b'){
        if(rx_data_uart4[3] == '1'){
          printf("Right Signal On");
          SET_BIT(tx_data_uart4[0], 1<<SIGNAL_RIGHT_BIT_POS);
        }
        else if(rx_data_uart4[3] == '0'){
          printf("Right Signal Off");
          CLEAR_BIT(tx_data_uart4[0], 1<<SIGNAL_RIGHT_BIT_POS);
        }
      }
      break;
    }
    case 'p': {
      if(rx_data_uart4[3] == '1'){
        printf("Position Light On");
        SET_BIT(tx_data_uart4[0], 1<<POSITION_BIT_POS);
      }
      else if(rx_data_uart4[3] == '0'){
        printf("Position Light Off");
        CLEAR_BIT(tx_data_uart4[0], 1<<POSITION_BIT_POS);
      }
      break;
    }
    case 'b': {
      if(rx_data_uart4[2] == 'l'){
        if(rx_data_uart4[3] == '1'){
          printf("Brake Light On");
          SET_BIT(tx_data_uart4[0], 1<<BRAKE_BIT_POS);
        }
        else if(rx_data_uart4[3] == '0'){
          printf("Brake Light Off");
          CLEAR_BIT(tx_data_uart4[0], 1<<BRAKE_BIT_POS);
        }
      }
      else if(rx_data_uart4[2] == 'e'){
        if(rx_data_uart4[3] == '1'){
          printf("ACK ERR");
          tx_header.Identifier = 0x6AB;
        }
        else if(rx_data_uart4[3] == '0'){
          printf("ACK OK");
          tx_header.Identifier = 0x128;
        }
      }
      else {
        uint8_t btn_nb = rx_data_uart4[2] -'0';
        if(rx_data_uart4[3] == '1'){
          SET_BIT(tx_data_can[0], 1<<btn_nb);
          printf("Button %d On", btn_nb);
        }
        else if(rx_data_uart4[3] == '0'){
          CLEAR_BIT(tx_data_can[0], 1<<btn_nb);
          printf("Button %d Off", btn_nb);
        }
        break;
      }
    }
  }

  printf("\n\n");

  printf("\rSent message: %02X\n\n", tx_data_can[0]);

  rx_uart4_len = 0;
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  printf("\rEntered error handler.\n");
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
