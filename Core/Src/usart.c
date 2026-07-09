/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    usart.c
  * @brief   This file provides code for the configuration
  *          of the USART instances.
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
#include "usart.h"

/* USER CODE BEGIN 0 */

#include <stdarg.h>
#include <stdio.h>
#include "usart.h"
#include "gpio.h"

typedef struct
{
  uint8_t cmd;
  uint8_t len;
  uint8_t data[UART1_PROTOCOL_MAX_DATA_LEN];
} UART1_ProtocolFrame;

static uint8_t uart1_rx_byte;
static volatile uint8_t uart1_frame_ready;
static UART1_ProtocolFrame uart1_rx_frame;

static uint8_t uart1_parse_state;
static uint8_t uart1_parse_cmd;
static uint8_t uart1_parse_len;
static uint8_t uart1_parse_index;
static uint8_t uart1_parse_checksum;
static uint8_t uart1_parse_data[UART1_PROTOCOL_MAX_DATA_LEN];
static uint8_t uart1_device_address;

static uint8_t UART1_ProtocolChecksum(uint8_t cmd, const uint8_t *data, uint8_t len);
static void UART1_ProtocolParseByte(uint8_t byte);
static void UART1_ProtocolHandleFrame(const UART1_ProtocolFrame *frame);
static void UART1_SendAck(uint8_t src_cmd, uint8_t status);
static void UART1_SendAddressAck(uint8_t src_cmd, uint8_t status, uint8_t address);
static void UART1_ProtocolResetParser(void);
static void UART1_ConfigStopWakeup(void);
static uint8_t UART1_IsValidDeviceAddress(uint8_t address);
static uint8_t UART1_LoadDeviceAddress(void);
static HAL_StatusTypeDef UART1_SaveDeviceAddress(uint8_t address);

/* USER CODE END 0 */

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;

/* USART1 init function */

void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 2400;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
	
  /* USER CODE BEGIN USART1_Init 2 */
  UART1_ConfigStopWakeup();
  UART1_ProtocolStart();
	
  /* USER CODE END USART1_Init 2 */
}
/* USART2 init function */

void MX_USART2_UART_Init(void)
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
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

void HAL_UART_MspInit(UART_HandleTypeDef* uartHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};
  if(uartHandle->Instance==USART1)
  {
  /* USER CODE BEGIN USART1_MspInit 0 */

  /* USER CODE END USART1_MspInit 0 */

  /** Initializes the peripherals clocks
  */
    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USART1;
    PeriphClkInit.Usart1ClockSelection = RCC_USART1CLKSOURCE_HSI;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
    {
      Error_Handler();
    }

    /* USART1 clock enable */
    __HAL_RCC_USART1_CLK_ENABLE();

    __HAL_RCC_GPIOB_CLK_ENABLE();
    /**USART1 GPIO Configuration
    PB7     ------> USART1_RX
    PB6     ------> USART1_TX
    */
    GPIO_InitStruct.Pin = GPIO_PIN_7|GPIO_PIN_6;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF0_USART1;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN USART1_MspInit 1 */
  HAL_NVIC_SetPriority(USART1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(USART1_IRQn);

  /* USER CODE END USART1_MspInit 1 */
  }
  else if(uartHandle->Instance==USART2)
  {
  /* USER CODE BEGIN USART2_MspInit 0 */

  /* USER CODE END USART2_MspInit 0 */

    /* USART2 clock enable */
    __HAL_RCC_USART2_CLK_ENABLE();

    __HAL_RCC_GPIOA_CLK_ENABLE();
    /**USART2 GPIO Configuration
    PA2     ------> USART2_TX
    PA3     ------> USART2_RX
    */
    GPIO_InitStruct.Pin = GPIO_PIN_2|GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF1_USART2;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN USART2_MspInit 1 */

  /* USER CODE END USART2_MspInit 1 */
  }
}

void HAL_UART_MspDeInit(UART_HandleTypeDef* uartHandle)
{

  if(uartHandle->Instance==USART1)
  {
  /* USER CODE BEGIN USART1_MspDeInit 0 */

  /* USER CODE END USART1_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_USART1_CLK_DISABLE();

    /**USART1 GPIO Configuration
    PB7     ------> USART1_RX
    PB6     ------> USART1_TX
    */
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_7|GPIO_PIN_6);

  /* USER CODE BEGIN USART1_MspDeInit 1 */
  HAL_NVIC_DisableIRQ(USART1_IRQn);

  /* USER CODE END USART1_MspDeInit 1 */
  }
  else if(uartHandle->Instance==USART2)
  {
  /* USER CODE BEGIN USART2_MspDeInit 0 */

  /* USER CODE END USART2_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_USART2_CLK_DISABLE();

    /**USART2 GPIO Configuration
    PA2     ------> USART2_TX
    PA3     ------> USART2_RX
    */
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_2|GPIO_PIN_3);

  /* USER CODE BEGIN USART2_MspDeInit 1 */

  /* USER CODE END USART2_MspDeInit 1 */
  }
}
void UART2_SendByte(uint8_t ch)
{
    HAL_UART_Transmit(&huart2, &ch, 1, 100);
}

void UART2_SendString(const char *str)
{
    while (*str)
    {
        UART2_SendByte((uint8_t)*str++);
    }
}

/* println 函数 */
void my_println(const char *fmt, ...)
{
    char buf[128];
    va_list args;
    
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    
    UART2_SendString(buf);
    UART2_SendString("\r\n");
}
/* USER CODE BEGIN 1 */

#define UART1_DEVICE_ADDRESS_MIN          1U
#define UART1_DEVICE_ADDRESS_MAX          200U
#define UART1_DEVICE_ADDRESS_DEFAULT      1U
#define UART1_ADDRESS_STORAGE_MAGIC       0x434A3130UL
#define UART1_ADDRESS_STORAGE_PAGE        (FLASH_PAGE_NB - 1U)
#define UART1_ADDRESS_STORAGE_ADDR        (FLASH_BASE + (UART1_ADDRESS_STORAGE_PAGE * FLASH_PAGE_SIZE))

static uint8_t UART1_ProtocolChecksum(uint8_t cmd, const uint8_t *data, uint8_t len)
{
  uint8_t checksum = cmd + len;

  for (uint8_t i = 0; i < len; ++i)
{
    checksum += data ? data[i] : 0U;
  }

  return checksum;
}

static uint8_t UART1_IsValidDeviceAddress(uint8_t address)
{
  return (address >= UART1_DEVICE_ADDRESS_MIN) && (address <= UART1_DEVICE_ADDRESS_MAX);
}

static uint8_t UART1_LoadDeviceAddress(void)
{
  const uint32_t *storage = (const uint32_t *)UART1_ADDRESS_STORAGE_ADDR;
  const uint8_t stored_address = (uint8_t)(storage[1] & 0xFFU);

  if ((storage[0] == UART1_ADDRESS_STORAGE_MAGIC) && UART1_IsValidDeviceAddress(stored_address))
  {
    return stored_address;
  }

  return UART1_DEVICE_ADDRESS_DEFAULT;
}

static HAL_StatusTypeDef UART1_SaveDeviceAddress(uint8_t address)
{
  FLASH_EraseInitTypeDef erase_init;
  uint32_t page_error = 0U;
  uint64_t data = 0U;
  HAL_StatusTypeDef status;

  if (!UART1_IsValidDeviceAddress(address))
  {
    return HAL_ERROR;
  }

  data = ((uint64_t)address << 32U) | UART1_ADDRESS_STORAGE_MAGIC;

  HAL_FLASH_Unlock();

  erase_init.TypeErase = FLASH_TYPEERASE_PAGES;
  erase_init.Banks = FLASH_BANK_1;
  erase_init.Page = UART1_ADDRESS_STORAGE_PAGE;
  erase_init.NbPages = 1U;

  status = HAL_FLASHEx_Erase(&erase_init, &page_error);
  if (status == HAL_OK)
  {
    status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD,
                               UART1_ADDRESS_STORAGE_ADDR,
                               data);
  }

  HAL_FLASH_Lock();

  if ((status == HAL_OK) && (UART1_LoadDeviceAddress() == address))
  {
    return HAL_OK;
  }

  return HAL_ERROR;
}

static void UART1_ProtocolResetParser(void)
{
  uart1_parse_state = 0U;
  uart1_parse_cmd = 0U;
  uart1_parse_len = 0U;
  uart1_parse_index = 0U;
  uart1_parse_checksum = 0U;
}

static void UART1_ConfigStopWakeup(void)
{
  UART_WakeUpTypeDef wakeup = {0};

  wakeup.WakeUpEvent = UART_WAKEUP_ON_READDATA_NONEMPTY;

  if (HAL_UARTEx_StopModeWakeUpSourceConfig(&huart1, wakeup) != HAL_OK)
  {
    Error_Handler();
  }
}

void UART1_PrepareStopWakeup(void)
{
  if (huart1.RxState == HAL_UART_STATE_READY)
  {
    (void)HAL_UART_Receive_IT(&huart1, &uart1_rx_byte, 1U);
  }

  __HAL_UART_CLEAR_FLAG(&huart1, UART_CLEAR_WUF);
  __HAL_UART_ENABLE_IT(&huart1, UART_IT_WUF);

  if (HAL_UARTEx_EnableStopMode(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
}

void UART1_ProtocolStart(void)
{
  UART1_ProtocolResetParser();
  uart1_device_address = UART1_LoadDeviceAddress();
  uart1_frame_ready = 0U;
  (void)HAL_UART_Receive_IT(&huart1, &uart1_rx_byte, 1U);
}

HAL_StatusTypeDef UART1_SendProtocolFrame(uint8_t cmd, const uint8_t *data, uint8_t len)
{
  uint8_t frame[UART1_PROTOCOL_MAX_DATA_LEN + 5U];

  if (len > UART1_PROTOCOL_MAX_DATA_LEN)
  {
    return HAL_ERROR;
  }

  frame[0] = UART1_PROTOCOL_HEADER1;
  frame[1] = UART1_PROTOCOL_HEADER2;
  frame[2] = cmd;
  frame[3] = len;

  for (uint8_t i = 0; i < len; ++i)
  {
    frame[4U + i] = data ? data[i] : 0U;
  }

  frame[4U + len] = UART1_ProtocolChecksum(cmd, data, len);
	my_println("UART1_CMD_LED_ALL_OFF");
  return HAL_UART_Transmit(&huart1, frame, (uint16_t)(len + 5U), 100U);
}

static void UART1_SendAck(uint8_t src_cmd, uint8_t status)
{
  uint8_t data[2];

  data[0] = src_cmd;
  data[1] = status;
  (void)UART1_SendProtocolFrame((status == 0U) ? UART1_CMD_ACK : UART1_CMD_NACK, data, sizeof(data));
}

static void UART1_SendAddressAck(uint8_t src_cmd, uint8_t status, uint8_t address)
{
  uint8_t data[3];

  data[0] = src_cmd;
  data[1] = status;
  data[2] = address;
  (void)UART1_SendProtocolFrame((status == 0U) ? UART1_CMD_ACK : UART1_CMD_NACK, data, sizeof(data));
}

static void UART1_ProtocolParseByte(uint8_t byte)
{
  switch (uart1_parse_state)
  {
    case 0U:
      if (byte == UART1_PROTOCOL_HEADER1)
      {
        uart1_parse_state = 1U;
      }
      break;

    case 1U:
      if (byte == UART1_PROTOCOL_HEADER2)
      {
        uart1_parse_state = 2U;
      }
      else
      {
        uart1_parse_state = (byte == UART1_PROTOCOL_HEADER1) ? 1U : 0U;
      }
      break;

    case 2U:
      uart1_parse_cmd = byte;
      uart1_parse_checksum = byte;
      uart1_parse_state = 3U;
      break;

    case 3U:
      uart1_parse_len = byte;
      uart1_parse_index = 0U;
      uart1_parse_checksum += byte;
      if (uart1_parse_len > UART1_PROTOCOL_MAX_DATA_LEN)
      {
        UART1_ProtocolResetParser();
      }
      else if (uart1_parse_len == 0U)
      {
        uart1_parse_state = 5U;
      }
      else
      {
        uart1_parse_state = 4U;
      }
      break;

    case 4U:
      uart1_parse_data[uart1_parse_index++] = byte;
      uart1_parse_checksum += byte;
      if (uart1_parse_index >= uart1_parse_len)
      {
        uart1_parse_state = 5U;
      }
      break;

    case 5U:
      if (byte == uart1_parse_checksum)
      {
        if (uart1_frame_ready == 0U)
        {
          uart1_rx_frame.cmd = uart1_parse_cmd;
          uart1_rx_frame.len = uart1_parse_len;
          for (uint8_t i = 0; i < uart1_parse_len; ++i)
          {
            uart1_rx_frame.data[i] = uart1_parse_data[i];
          }
          uart1_frame_ready = 1U;
        }
        else
        {
          /* Drop the frame if the previous one has not been handled. */
        }
      }
      UART1_ProtocolResetParser();
      break;

    default:
      UART1_ProtocolResetParser();
      break;
  }
}

static void UART1_ProtocolHandleFrame(const UART1_ProtocolFrame *frame)
{
  uint8_t status = 0U;

  if (frame == NULL)
  {
    return;
  }

  switch (frame->cmd)
  {
    case UART1_CMD_PING:
      break;

    case UART1_CMD_LED1_ON:
			
      LED1_ON();
      break;

    case UART1_CMD_LED2_ON:
			
      LED2_ON();
			
      break;

    case UART1_CMD_LED_ALL_OFF:
      LED_ALL_OFF();
      break;

    case UART1_CMD_VALVE1_ON:
      HAL_Delay(20);
      UART1_SendAck(frame->cmd, status);
      HAL_Delay(20);
			SLEEP_ENTER();
			HAL_Delay(20);
      VALVE1_ON();
			HAL_Delay(100);
			VALUE_ALL_OFF();
			HAL_Delay(20);
			SLEEP_EXIT();
      return;

    case UART1_CMD_VALVE_ALL_OFF:
      HAL_Delay(20);
      UART1_SendAck(frame->cmd, status);
      HAL_Delay(20);
			SLEEP_ENTER();
			HAL_Delay(20);
      VALVE1_OFF();
			HAL_Delay(100);
			VALUE_ALL_OFF();
			HAL_Delay(20);
			SLEEP_EXIT();
			
      return;

    case UART1_CMD_SLEEP_ENTER:
      HAL_Delay(20);
      UART1_SendAck(frame->cmd, status);
      HAL_Delay(20);
      SLEEP_ENTER();
      return;

    case UART1_CMD_SLEEP_EXIT:
      HAL_Delay(20);
      UART1_SendAck(frame->cmd, status);
      HAL_Delay(20);
      SLEEP_EXIT();
      return;

    case UART1_CMD_SET_ADDRESS:
      if (frame->len != 1U)
      {
        status = 1U;
      }
      else if (!UART1_IsValidDeviceAddress(frame->data[0]))
      {
        status = 2U;
      }
      else if (UART1_SaveDeviceAddress(frame->data[0]) != HAL_OK)
      {
        status = 4U;
      }
      else
      {
        uart1_device_address = frame->data[0];
      }
      HAL_Delay(20);
      UART1_SendAddressAck(frame->cmd, status, uart1_device_address);
      return;

    case UART1_CMD_GET_ADDRESS:
      if (frame->len != 0U)
      {
        status = 1U;
      }
      HAL_Delay(20);
      UART1_SendAddressAck(frame->cmd, status, uart1_device_address);
      return;

    default:
      status = 3U;
      break;
  }
	HAL_Delay(20);
  UART1_SendAck(frame->cmd, status);
}

void UART1_ProtocolTask(void)
{
  UART1_ProtocolFrame frame;

  if (uart1_frame_ready == 0U)
  {
    return;
  }

  __disable_irq();
  frame = uart1_rx_frame;
  uart1_frame_ready = 0U;
  __enable_irq();

  UART1_ProtocolHandleFrame(&frame);
}

void UART1_ProtocolDelay(uint32_t ms)
{
  while (ms-- > 0U)
  {
    UART1_ProtocolTask();
    HAL_Delay(1U);
  }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1)
  {
    UART1_ProtocolParseByte(uart1_rx_byte);
    (void)HAL_UART_Receive_IT(&huart1, &uart1_rx_byte, 1U);
  }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1)
  {
    UART1_ProtocolResetParser();
    (void)HAL_UART_Receive_IT(&huart1, &uart1_rx_byte, 1U);
  }
}

/* USER CODE END 1 */

