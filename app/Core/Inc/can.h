/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    can.h
  * @brief   This file contains all the function prototypes for
  *          the can.c file
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2023 STMicroelectronics.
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
#ifndef __CAN_H__
#define __CAN_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

extern CAN_HandleTypeDef hcan;

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

void MX_CAN_Init(void);

/* USER CODE BEGIN Prototypes */

typedef struct {
	uint32_t baud;
	uint16_t pre;
	uint8_t  sjw;
	uint8_t  bs1;
	uint8_t  bs2;
}CanBautRate_t;

typedef struct
{
	CAN_RxHeaderTypeDef Header; 
	uint8_t Data[64];
	
	uint16_t id;
	uint8_t len;
	uint8_t check;
	uint8_t bus;
} CanRxMsg;



#define RxMessLength 10

// extern  CanTxMsg  TxMessage;
extern  CanRxMsg RxMessage[4][RxMessLength];
extern volatile uint8_t RxMessRead[4];
extern volatile uint8_t RxMessWrite[4];

uint16_t CanSentData( CAN_HandleTypeDef *hcan, uint32_t ulID,uint8_t *punWriteData,uint8_t Size,uint8_t mode);
uint16_t SendToBus( uint32_t ulID,uint8_t *punWriteData,uint8_t Size, uint8_t Bus );

void SetNodeID( CAN_HandleTypeDef *hcan, uint8_t ID );
uint8_t SetCanBaudRate( CAN_HandleTypeDef *hcan, uint32_t baud);
int8_t IsBaudRateVaild(uint32_t baud);
void OutInfo(void);


/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __CAN_H__ */

