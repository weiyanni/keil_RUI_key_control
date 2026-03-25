/**
***************************************************************************
* @file           : mycrc.h
* @brief          : 本项目用到的CRC算法
* @Author		  		: rituals
* @attention      :
* 
* Copyright (c) 2024 Z13
****************************************************************************
*/

#ifndef __MYCRC_H_
#define __MYCRC_H_


/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"


#define crc16_modbus   do_crc16_modbus_table

extern volatile uint32_t ComputedCRC;
extern uint32_t ExpectedCRC;

unsigned short do_crc16_modbus_table(unsigned char *ptr, int len);
unsigned short do_crc16_modbus(unsigned char *ptr, int len);
uint32_t Software_CRC32(uint8_t *pData, uint32_t Len, uint32_t InitVal);



#endif /*__MYCRC_H_ */

