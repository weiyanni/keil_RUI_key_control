/**
***************************************************************************
* @file           : IAP.c
* @brief          : 升级跳转功能模块
* @Author		      : zhanglf
* @attention      :
*
* Copyright (c) 2021 Z13
****************************************************************************
*/

#include "User.h"


iapfun jump2app;


//****************************************************************************** 
// 函数名称:  IapLoadApp
// 函数功能:  跳转到应用程序段
// 输入参数:
//  appxaddr - 用户代码起始地址
// 返回值:    无
//****************************************************************************** 
void IapLoadApp(uint32_t appxaddr)
{
    if (((*(volatile uint32_t *)appxaddr) & 0x2FFE0000) == 0x20000000)
    {
        // 1. 关闭全局中断
        __disable_irq();

        // 2. 重点：复位所有外设（这就是你理解中的“清除”）
				// 这会让所有硬件寄存器回到上电状态，停止所有 DMA、CAN 和定时器
				HAL_RCC_DeInit();
				HAL_DeInit();

				// 3. 彻底停掉 SysTick
				SysTick->CTRL = 0;
				SysTick->LOAD = 0;
				SysTick->VAL = 0;

				// 4. 清除所有待处理的中断标志位
				for (int i = 0; i < 8; i++) {
						NVIC->ICER[i] = 0xFFFFFFFF;
						NVIC->ICPR[i] = 0xFFFFFFFF;
				}

        // 4. 获取跳转地址
        jump2app = (iapfun) * (volatile uint32_t *)(appxaddr + 4);

        // 5. 初始化 APP 堆栈指针
        __set_MSP(*(volatile uint32_t *)appxaddr);

        // 6. 跳转
        jump2app();
    }
}














