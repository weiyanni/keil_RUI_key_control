/**
***************************************************************************
* @file           : init.h
* @brief          : 设备初始化模块
* @Author		      : zhang13
* @attention      :
* 
* Copyright (c) 2021 Z13
****************************************************************************
*/


#ifndef __INIT_H_
#define __INIT_H_


/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"
#include "main.h"

// STM32F103C8T6 (64KB) 最后一页地址 (Page 63)
#define FLASH_SAVE_ADDR  0x0800F800

typedef struct
{
    char month[5];
    int y, m, d, h, min, s;
    uint8_t v[4];
}Date_t;


extern Date_t date;
extern uint32_t UniCode;
extern uint8_t GotoRestart;
extern uint32_t UniqueKey;
extern uint16_t UniqueKey16;

void DriveInit(void);

void GetDevUniqueKey(void);
void Init_SystemData(void);
void ChipReadRrotectionEnable(void);


void Factory_Reset( void );
void sys_shutdown( void );
void sys_reboot( void );

void Save_System_Mode_To_Flash(SystemMode_t mode);
SystemMode_t Load_System_Mode_From_Flash(void);


#endif /*__INIT_H_ */

