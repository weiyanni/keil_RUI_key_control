/**
***************************************************************************
* @file           : IAP.h
* @brief          : 升级跳转功能模块
* @Author		  : zhanglf
* @attention      :
* 
* Copyright (c) 2021 Z13
****************************************************************************
*/

#ifndef __IAP_H__
#define __IAP_H__

#include "stm32f1xx_hal.h"


typedef  void (*iapfun)(void);				                      // 定义一个函数类型的参数.
void IapLoadApp(uint32_t appxaddr);			                  // 执行flash里面的app程序


#endif


