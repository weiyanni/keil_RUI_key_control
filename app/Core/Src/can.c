/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    can.c
  * @brief   This file provides code for the configuration
  *          of the CAN instances.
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
/* Includes ------------------------------------------------------------------*/
#include "can.h"

/* USER CODE BEGIN 0 */

#include "User.h"

CanRxMsg RxMessage[4][RxMessLength];
volatile uint8_t RxMessRead[4];
volatile uint8_t RxMessWrite[4];


// CAN 时钟主频 42 M,采样�? > 60, 精度误差均为 0%
CanBautRate_t BautRateList[] = {
	// 波特�?    分频  sjw    bs1   bs2  
	{5000    ,   840 , 1  ,   6   , 3  },
	{10000   ,   420 , 1  ,   6   , 3  },
	{20000   ,   210 , 1  ,   6   , 3  },
	{25000   ,   168 , 1  ,   6   , 3  },
	{40000   ,   105 , 1  ,   6   , 3  },
	{50000   ,   105 , 1  ,   5   , 2  },
	{62500   ,   84  , 1  ,   5   , 2  },
	{80000   ,   87  , 1  ,   3   , 2  },
	{100000  ,   70  , 1  ,   3   , 2  },
	{125000  ,   56  , 1  ,   3   , 2  },
	{200000  ,   35  , 1  ,   3   , 2  },
	{250000  ,   28  , 1  ,   3   , 2  },
	{400000  ,   5   , 1  ,  13   , 7  },
	{500000  ,   7   , 1  ,   7   , 4  },
	{800000  ,   4   , 1  ,   8   , 4  },
	{1000000 ,   7   , 1  ,   3   , 2  },
};

/* USER CODE END 0 */

CAN_HandleTypeDef hcan;

/* CAN init function */
void MX_CAN_Init(void)
{

  /* USER CODE BEGIN CAN_Init 0 */

  /* USER CODE END CAN_Init 0 */

  /* USER CODE BEGIN CAN_Init 1 */

  /* USER CODE END CAN_Init 1 */
  hcan.Instance = CAN1;
  hcan.Init.Prescaler = 6;
  hcan.Init.Mode = CAN_MODE_NORMAL;
  hcan.Init.SyncJumpWidth = CAN_SJW_1TQ;
  hcan.Init.TimeSeg1 = CAN_BS1_3TQ;
  hcan.Init.TimeSeg2 = CAN_BS2_2TQ;
  hcan.Init.TimeTriggeredMode = DISABLE;
  hcan.Init.AutoBusOff = ENABLE;
  hcan.Init.AutoWakeUp = DISABLE;
  hcan.Init.AutoRetransmission = ENABLE;
  hcan.Init.ReceiveFifoLocked = DISABLE;
  hcan.Init.TransmitFifoPriority = ENABLE;
  if (HAL_CAN_Init(&hcan) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN CAN_Init 2 */

  /* USER CODE END CAN_Init 2 */

}

void HAL_CAN_MspInit(CAN_HandleTypeDef* canHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(canHandle->Instance==CAN1)
  {
  /* USER CODE BEGIN CAN1_MspInit 0 */

  /* USER CODE END CAN1_MspInit 0 */
    /* CAN1 clock enable */
    __HAL_RCC_CAN1_CLK_ENABLE();

    __HAL_RCC_GPIOB_CLK_ENABLE();
    /**CAN GPIO Configuration
    PB8     ------> CAN_RX
    PB9     ------> CAN_TX
    */
    GPIO_InitStruct.Pin = GPIO_PIN_8;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_9;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    __HAL_AFIO_REMAP_CAN1_2();

    /* CAN1 interrupt Init */
    HAL_NVIC_SetPriority(USB_LP_CAN1_RX0_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(USB_LP_CAN1_RX0_IRQn);
  /* USER CODE BEGIN CAN1_MspInit 1 */
		__HAL_CAN_ENABLE_IT(canHandle,CAN_IT_RX_FIFO0_MSG_PENDING);
  /* USER CODE END CAN1_MspInit 1 */
  }
}

void HAL_CAN_MspDeInit(CAN_HandleTypeDef* canHandle)
{

  if(canHandle->Instance==CAN1)
  {
  /* USER CODE BEGIN CAN1_MspDeInit 0 */

  /* USER CODE END CAN1_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_CAN1_CLK_DISABLE();

    /**CAN GPIO Configuration
    PB8     ------> CAN_RX
    PB9     ------> CAN_TX
    */
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_8|GPIO_PIN_9);

    /* CAN1 interrupt Deinit */
    HAL_NVIC_DisableIRQ(USB_LP_CAN1_RX0_IRQn);
  /* USER CODE BEGIN CAN1_MspDeInit 1 */

  /* USER CODE END CAN1_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */


//****************************************************************************** 
// 函数名称:  CanSentData
// 函数功能:  CAN发鿁数捿
// 输入参数:  
// 	ulID          - can数据帧ID/设备ID
// 	punWriteData  - 发鿁数据首地�? 
// 	Size          - 发鿁数据个数，单位字�?
// 	mode          - 数据帧模式，0 标准帧， 1 扩展�?
// 返回�?:    0 失败 �? 1 成功
//****************************************************************************** 
uint16_t CanSentData( CAN_HandleTypeDef *hcan, uint32_t ulID,uint8_t *punWriteData,uint8_t Size,uint8_t mode)
{
	 
	CAN_TxHeaderTypeDef Header;
	uint32_t TxMailbox = NULL;
	
	if( mode )  //  拓展帧格�?
	{
		Header.IDE = CAN_ID_EXT;
		Header.ExtId = ulID;
	}
	else        //  标准帧格�?
	{
		Header.IDE = CAN_ID_STD;
		Header.StdId = ulID;
	}
	Header.DLC = Size;
	Header.RTR = CAN_RTR_DATA;
	Header.TransmitGlobalTime = DISABLE;
	HAL_CAN_AddTxMessage( hcan, &Header, (uint8_t *)punWriteData, &TxMailbox );
	
	if( TxMailbox == NULL ) return 0;
	else return 1;
	
}


//****************************************************************************** 
// 函数名称:  SendToBus
// 函数功能:  设备CAN总线响应
// 输入参数:  
// 	ulID          - can数据帧ID/设备ID
// 	punWriteData  - 发鿁数据首地�? 
// 	Size          - 发鿁数据个数，单位字�?
//  Bus          -  数据总线�? 0 - CAN , 1 - TTL , 2 - 485  3 - 232 
// 返回�?:    0 失败 �? 1 成功
//****************************************************************************** 
uint16_t SendToBus( uint32_t ulID,uint8_t *punWriteData,uint8_t Size, uint8_t Bus )
{
	uint16_t ret = 0;
	uint8_t check,i;
	uint8_t *pdat;
	static Frame_t cmd1;
	//UART_HandleTypeDef *phandle = TTLHandle;
	
	switch(Bus)
	{
		case BUS_CAN  : ret = CanSentData( &hcan, ulID, punWriteData, Size, 0 ); break; 

		case BUS_232  : 
		case BUS_TTL  : 
		case BUS_485  : 

//			if( Bus == BUS_232 ) phandle = RS232Handle; 
//			else if( Bus == BUS_TTL ) phandle = TTLHandle;
//			else if( Bus == BUS_485 ) phandle = RS485Handle;

//			if( phandle->gState == HAL_UART_STATE_READY )
//			{
//				check = 0;
//				pdat = (uint8_t *)(&cmd1);
//				cmd1.head = CMD_HEAD;
//				cmd1.id   = ulID;
//				cmd1.len  = Size;
//				memcpy( cmd1.dat , punWriteData, Size );

//				for(i=0; i<Size+4; i++)
//				{ 
//					check += pdat[i];
//				}
//				pdat[i] = check;
//				cmd1.check = check;

//				En485Tx(phandle,1);
//				HAL_UART_Transmit_DMA(phandle, pdat, Size+ 5 );	
//				ret = 1;
//			}
//			else ret = 0;
			break;  
		
		default: 
			break;
	}
	
	return ret;
	
	
}



//****************************************************************************** 
// 函数名称:  SetNodeID
// 函数功能:  设备CAN节点ID设置
// 输入参数:  
// 	ulID          - 要设置的设备ID
// 返回�?:    �?
//****************************************************************************** 
void SetNodeID( CAN_HandleTypeDef *hcan, uint8_t ID )
{
	uint32_t temp;
	uint32_t offset = 0;
	CAN_FilterTypeDef FilterConfig;
	
	#if  0
	
	// 标准帧ID滤波设置
	temp = ID<<21;
	FilterConfig.FilterIdHigh = temp>>16;    
	FilterConfig.FilterIdLow = temp;         
	FilterConfig.FilterMaskIdHigh = (0x7f0<<21)>>16;
	FilterConfig.FilterMaskIdLow = 0xffff;      
	FilterConfig.FilterFIFOAssignment = CAN_FILTER_FIFO0; 
	FilterConfig.FilterBank = 0 + offset;          
	FilterConfig.FilterMode = CAN_FILTERMODE_IDMASK;            
	FilterConfig.FilterScale = CAN_FILTERSCALE_32BIT;        
	FilterConfig.FilterActivation = ENABLE;    
	FilterConfig.SlaveStartFilterBank = 13; 
	HAL_CAN_ConfigFilter(hcan, &FilterConfig);
	
	temp = 0x1fe<<21;
	FilterConfig.FilterIdHigh = temp>>16;    
	FilterConfig.FilterIdLow = temp;         
	FilterConfig.FilterMaskIdHigh = 0xffff;   
	FilterConfig.FilterMaskIdLow = 0xffff;      
	FilterConfig.FilterFIFOAssignment = CAN_FILTER_FIFO0; 
	FilterConfig.FilterBank = 1 + offset;          
	FilterConfig.FilterMode = CAN_FILTERMODE_IDMASK;            
	FilterConfig.FilterScale = CAN_FILTERSCALE_32BIT;        
	FilterConfig.FilterActivation = ENABLE;    
	FilterConfig.SlaveStartFilterBank = 13; 
	HAL_CAN_ConfigFilter(hcan, &FilterConfig);
	
	temp = 0x100<<21;
	FilterConfig.FilterIdHigh = temp>>16;    
	FilterConfig.FilterIdLow = temp;         
	FilterConfig.FilterMaskIdHigh = (0x7f0<<21)>>16;   
	FilterConfig.FilterMaskIdLow = 0xffff;      
	FilterConfig.FilterFIFOAssignment = CAN_FILTER_FIFO0; 
	FilterConfig.FilterBank = 2 + offset;          
	FilterConfig.FilterMode = CAN_FILTERMODE_IDMASK;            
	FilterConfig.FilterScale = CAN_FILTERSCALE_32BIT;        
	FilterConfig.FilterActivation = ENABLE;    
	FilterConfig.SlaveStartFilterBank = 13; 
	HAL_CAN_ConfigFilter(hcan, &FilterConfig);
	
	

	// 扩展帧ID滤波设置
	temp = (ID<<3) | (1<<2);
	FilterConfig.FilterIdHigh = temp>>16;    
	FilterConfig.FilterIdLow = temp;         
	FilterConfig.FilterMaskIdHigh = 0xffff;   
	FilterConfig.FilterMaskIdLow = 0xff87;  // (1<<2);      
	FilterConfig.FilterFIFOAssignment = CAN_FILTER_FIFO0; 
	FilterConfig.FilterBank = 3 + offset;          
	FilterConfig.FilterMode = CAN_FILTERMODE_IDMASK;            
	FilterConfig.FilterScale = CAN_FILTERSCALE_32BIT;         
	FilterConfig.FilterActivation = ENABLE;    
	FilterConfig.SlaveStartFilterBank = 13; 
	HAL_CAN_ConfigFilter(hcan, &FilterConfig);
	
	temp = (0x1fe<<3) | (1<<2);
	FilterConfig.FilterIdHigh = temp>>16;   
	FilterConfig.FilterIdLow = temp;        
	FilterConfig.FilterMaskIdHigh = 0xffff;   
	FilterConfig.FilterMaskIdLow = 0xffff; // (1<<2);      
	FilterConfig.FilterFIFOAssignment = CAN_FILTER_FIFO0; 
	FilterConfig.FilterBank = 4 + offset;          
	FilterConfig.FilterMode = CAN_FILTERMODE_IDMASK;            
	FilterConfig.FilterScale = CAN_FILTERSCALE_32BIT;         
	FilterConfig.FilterActivation = ENABLE;    
	FilterConfig.SlaveStartFilterBank = 13; 
	HAL_CAN_ConfigFilter(hcan, &FilterConfig);
	
	
	temp = (0x100<<3) | (1<<2);
	FilterConfig.FilterIdHigh = temp>>16;   
	FilterConfig.FilterIdLow = temp;        
	FilterConfig.FilterMaskIdHigh = 0xffff;   
	FilterConfig.FilterMaskIdLow = 0xff87;  // (1<<2);      
	FilterConfig.FilterFIFOAssignment = CAN_FILTER_FIFO0; 
	FilterConfig.FilterBank = 5 + offset;          
	FilterConfig.FilterMode = CAN_FILTERMODE_IDMASK;            
	FilterConfig.FilterScale = CAN_FILTERSCALE_32BIT;         
	FilterConfig.FilterActivation = ENABLE;    
	FilterConfig.SlaveStartFilterBank = 13; 
	HAL_CAN_ConfigFilter(hcan, &FilterConfig);
	
	
	#else
	
	// 标准帧ID滤波设置
	temp = ID<<21;
	FilterConfig.FilterIdHigh = temp>>16;    
	FilterConfig.FilterIdLow = temp;         
	FilterConfig.FilterMaskIdHigh = (0x000<<21)>>16;
	FilterConfig.FilterMaskIdLow = 0x0000;      
	FilterConfig.FilterFIFOAssignment = CAN_FILTER_FIFO0; 
	FilterConfig.FilterBank = 0 + offset;          
	FilterConfig.FilterMode = CAN_FILTERMODE_IDMASK;            
	FilterConfig.FilterScale = CAN_FILTERSCALE_32BIT;        
	FilterConfig.FilterActivation = ENABLE;    
	FilterConfig.SlaveStartFilterBank = 13; 
	HAL_CAN_ConfigFilter(hcan, &FilterConfig);
	

	// 扩展帧ID滤波设置
	temp = (ID<<3) | (1<<2);
	FilterConfig.FilterIdHigh = temp>>16;    
	FilterConfig.FilterIdLow = temp;         
	FilterConfig.FilterMaskIdHigh = 0x0000;   
	FilterConfig.FilterMaskIdLow = (1<<2);      
	FilterConfig.FilterFIFOAssignment = CAN_FILTER_FIFO0; 
	FilterConfig.FilterBank = 3 + offset;          
	FilterConfig.FilterMode = CAN_FILTERMODE_IDMASK;            
	FilterConfig.FilterScale = CAN_FILTERSCALE_32BIT;         
	FilterConfig.FilterActivation = ENABLE;    
	FilterConfig.SlaveStartFilterBank = 13; 
	HAL_CAN_ConfigFilter(hcan, &FilterConfig);
	
	
	#endif


		
}



//*************************************************************************************************
// 函数名称:  SetCanBaudRate
// 函数功能:  设置CAN通信波特�?
// 输入参数:  
//    baud   - 新波特率
// 返回�?:  0 - 失败  1 - 成功
//**************************************************************************************************
uint8_t SetCanBaudRate( CAN_HandleTypeDef *hcan, uint32_t baud)
{
	uint8_t ret = 0;
	int8_t j = IsBaudRateVaild(baud);
	
	if( -1 != j )
	{
		// 在这时里完成CAN波特率更�? ,�?3步：
		// 1，停止CAN �?
		HAL_CAN_Stop(hcan);

		// 2，改参数
		MODIFY_REG( hcan->Instance->BTR, CAN_BTR_SJW, 	(BautRateList[j].sjw-1)<<CAN_BTR_SJW_Pos ); 
		MODIFY_REG( hcan->Instance->BTR, CAN_BTR_BRP, 	(BautRateList[j].pre-1)<<CAN_BTR_BRP_Pos ); 
		MODIFY_REG( hcan->Instance->BTR, CAN_BTR_TS1, 	(BautRateList[j].bs1-1)<<CAN_BTR_TS1_Pos ); 
		MODIFY_REG( hcan->Instance->BTR, CAN_BTR_TS2, 	(BautRateList[j].bs2-1)<<CAN_BTR_TS2_Pos );
		
		// 3，开启CAN
		HAL_CAN_Start(hcan);
		
		ret = 1;
	}
	// else  //  如果不支持则保持默认波特率即可！�?
	
	
	return ret;
}


//*************************************************************************************************
// 函数名称:  IsBaudRateVaild
// 函数功能:  判断波特率是否有效（支持�? 
// 输入参数:  
//    baud   - 要判断的波特�?
// 返回�?:  -1 - 不支持， 其它 - 支持
//**************************************************************************************************
int8_t IsBaudRateVaild(uint32_t baud)
{
	int8_t ret = -1;
	uint8_t i  = 0;
	uint8_t count  = sizeof(BautRateList)/sizeof(CanBautRate_t);
	
	for( i =0;i<count;i++ )
	{
		if( baud == BautRateList[i].baud ) break;
	}
	
	// 如果列表中有，则返回列表索引
	if( i < count ) ret = i;

	return ret;
}


/* USER CODE END 1 */
