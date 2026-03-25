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


unsigned short do_crc16_modbus_table(unsigned char *ptr, int len);
unsigned short do_crc16_modbus(unsigned char *ptr, int len);




#endif /*__MYCRC_H_ */

