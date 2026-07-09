/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    usart.h
  * @brief   This file contains all the function prototypes for
  *          the usart.c file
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
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __USART_H__
#define __USART_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

extern UART_HandleTypeDef huart1;

extern UART_HandleTypeDef huart2;

/* USER CODE BEGIN Private defines */
#define UART1_PROTOCOL_HEADER1       0x55U
#define UART1_PROTOCOL_HEADER2       0xAAU
#define UART1_PROTOCOL_MAX_DATA_LEN  32U

#define UART1_CMD_PING               0x01U
#define UART1_CMD_LED1_ON            0x10U
#define UART1_CMD_LED2_ON            0x11U
#define UART1_CMD_LED_ALL_OFF        0x12U
#define UART1_CMD_VALVE1_ON          0x20U
#define UART1_CMD_VALVE_ALL_OFF      0x21U
#define UART1_CMD_SLEEP_ENTER        0x30U
#define UART1_CMD_SLEEP_EXIT         0x31U
#define UART1_CMD_SET_ADDRESS        0x40U
#define UART1_CMD_GET_ADDRESS        0x41U
#define UART1_CMD_ACK                0x80U
#define UART1_CMD_NACK               0x7FU

/* USER CODE END Private defines */

void MX_USART1_UART_Init(void);
void MX_USART2_UART_Init(void);

/* USER CODE BEGIN Prototypes */
void my_println(const char *fmt, ...);
void UART1_PrepareStopWakeup(void);
void UART1_ProtocolStart(void);
void UART1_ProtocolTask(void);
void UART1_ProtocolDelay(uint32_t ms);
HAL_StatusTypeDef UART1_SendProtocolFrame(uint8_t cmd, const uint8_t *data, uint8_t len);
/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __USART_H__ */

