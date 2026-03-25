/**
***************************************************************************
* @file           : delay.c
* @brief          : 精确延时功能模块
* @Author		      : zhang13
* @attention      :
* 
* Copyright (c) 2021 Z13
****************************************************************************
*/

#include "User.h"


uint32_t usTicks = 72,msTicks=72000;
uint32_t sysTickUptime = 72000000;


//****************************************************************************** 
// 函数名称:  DelayInit
// 函数功能:  Delay功能初始化
// 输入参数:  无
// 返回值:    无
//****************************************************************************** 
void DelayInit(void)
{
		sysTickUptime = HAL_RCC_GetSysClockFreq();
    usTicks = sysTickUptime / 1000000; 
		msTicks = sysTickUptime / 1000;
	
}






//****************************************************************************** 
// 函数名称:  DelayDeInit
// 函数功能:  Delay功能复位
// 输入参数:  无
// 返回值:    无
//****************************************************************************** 
void DelayDeInit(void)
{


}


//****************************************************************************** 
// 函数名称:  Delay_us
// 函数功能:  微秒级延时  延时nus  nus < 1000 
// 输入参数:
//   nus  -  延时时间（us）
// 返回值:    无
//****************************************************************************** 
void Delay_us(uint32_t nus)
{
		register uint32_t usConut,usEnd,usStart=SysTick->VAL;
		nus = nus*usTicks;

	
	  if( nus > (msTicks-100) ) nus = (msTicks-100);
	
	  do{
	      usEnd = SysTick->VAL;
			  usConut = (msTicks + usStart-usEnd)%msTicks;
    } while ( usConut < nus );
}



//****************************************************************************** 
// 函数名称:  Delay_ns
// 函数功能:  纳秒级延时 , 这个函数建议在不同平台实测一下，以保证精度
// 输入参数:
//   ns  -  延时时间纳秒（ns）
// 返回值:    无
//****************************************************************************** 
void Delay_ns(uint32_t ns)
{
	uint32_t i = 0;
	
	ns =  ns * usTicks  / 1000 / 2;
	
	__disable_irq();
	
	for(i=0;i<ns;i++)
	{
		;
	}
	
	__enable_irq();
}



//****************************************************************************** 
// 函数名称:  Delay_ms
// 函数功能:  ms延时函数
// 输入参数:  
//  nms  - 延时间间（ms）
// 返回值:    无
//****************************************************************************** 
void Delay_ms(uint16_t nms)
{
//		uint16_t i = 0;
//		for( ;i < nms; i++ ) 
//		{
//			delay_us(400);
//			delay_us(400);
//			delay_us(200);
//		}
	HAL_Delay(nms);
}





//****************************************************************************** 
// 函数名称:  GetTickUs
// 函数功能:  得到当前us时间搓
// 输入参数:  无
// 返回值:    us时间搓
//****************************************************************************** 
uint32_t GetTickUs(void)
{

}



//****************************************************************************** 
// 函数名称:  DwtDelay_us
// 函数功能:  微秒延时函数，最长延时23s
// 输入参数:  无
// 返回值:    无
//****************************************************************************** 
void DwtDelay_us(uint32_t us)
{
    uint32_t ticks;
    uint32_t told;
	
		if( us > 23000000 ) us = 23000000;

    #if (CPU_TS_INIT_IN_DELAY_FUNCTION)
    DelayInit();
    #endif



    #if (CPU_TS_INIT_IN_DELAY_FUNCTION)
    DelayDeInit();
    #endif
}




//****************************************************************************** 
// 函数名称:  GetTimeUs
// 函数功能:  得到us时间搓
// 输入参数:  
// 返回值:   时间搓，单位US
//****************************************************************************** 
uint64_t GetTimeUs(void)
{
	#define FULL_SYSTICK ((1<<24) - 1)
	uint64_t u64Time;
	uint32_t ms = uwTick;
	uint32_t us = (msTicks + FULL_SYSTICK - SysTick->VAL)%msTicks;
	
	if( uwTick != ms )
	{
		ms = uwTick;
		us = (msTicks + FULL_SYSTICK - SysTick->VAL)%msTicks;
	}
	u64Time = (uint64_t)ms*1000 + us;
	
	return u64Time;
	
}



/*********************************************************************
*@ Description:ms超时判断，精度1ms
* @param      :
				tstart - 起始时间
				vaule  - 超时时间
* @return     : 0 - 未超时， 1 - 已超时
*********************************************************************/
uint8_t AssertTime( uint32_t tstart, uint32_t vaule )
{
    return ( (uwTick - tstart) > vaule);
}


