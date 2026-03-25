/**
***************************************************************************
* @file           : delay.h
* @brief          : 精确延时功能模块
* @Author		      : zhang13
* @attention      :
* 
* Copyright (c) 2021 Z13
****************************************************************************
*/

#ifndef _DELAY_H_
#define _DELAY_H_ 	

#include "stm32f1xx_hal.h"

#define CPU_TS_INIT_IN_DELAY_FUNCTION   1 


extern uint32_t usTicks,msTicks;
extern uint32_t sysTickUptime;

extern void DelayInit(void);		    								   
extern void Delay_us(uint32_t nus);
extern void Delay_ns(uint32_t ns);
extern void Delay_ms(uint16_t nms);
extern void DwtDelay_us(uint32_t us);
extern uint8_t AssertTime( uint32_t Tstart, uint32_t Tspan );
extern uint64_t GetTimeUs(void);
extern uint8_t AssertTime( uint32_t tstart, uint32_t vaule );

#endif

