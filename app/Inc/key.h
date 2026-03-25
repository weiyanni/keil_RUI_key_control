/*********************************************************************
File name:      key.h
Author:         zhanglf
Version:        v1.0
Date:           2023.04.16
Description:    按键驱动
								
Others:         

History:        
*********************************************************************/


#ifndef __KEY_H_
#define __KEY_H_

#include "stdbool.h"
#include "stm32f1xx_hal.h"

enum {
  ekey_idle,
	ekey_down,
	ekey_up,
};



#define keynum 2



#define  EKY_SHORT_D0 	    0x0001 
#define  KEY_LONG_1S_D0     0x0002 
#define  KEY_LONG_3S_D0 		0x0003 
#define  KEY_LONG_5S_D0 		0x0004 

#define  EKY_SHORT_D1 	    0x0010
#define  KEY_LONG_1S_D1     0x0020
#define  KEY_LONG_3S_D1 		0x0030
#define  KEY_LONG_5S_D1 		0x0040


#define  KEY_POWER_ON       KEY_LONG_3S_D0   // 开机
#define  KEY_POWER_OFF  	  KEY_LONG_5S_D0   // 关机
#define  KEY_WAKE_UP        EKY_SHORT_D0     // 唤醒
#define  KEY_ENTER_SLEEP  	KEY_LONG_1S_D0   // 进入休眼

// 基础动作定义
#define EVENT_CLICK          0x01 //单击
#define EVENT_DOUBLE         0x02 //双击
#define EVENT_LONG_1S        0x03 //长按1秒
#define EVENT_LONG_3S        0x04 //长按3秒

// 组合 ID 生成宏：高 8 位是按键索引，低 8 位是动作类型
#define KEY_EVENT(btn_idx, evt)   (((btn_idx) << 8) | (evt))

// 预定义具体的按键事件，方便在 switch 中使用
#define KEY1_CLICK        KEY_EVENT(0, EVENT_CLICK)
#define KEY1_DOUBLE       KEY_EVENT(0, EVENT_DOUBLE)
#define KEY1_LONG         KEY_EVENT(0, EVENT_LONG_1S)

#define KEY2_CLICK        KEY_EVENT(1, EVENT_CLICK)
#define KEY2_DOUBLE       KEY_EVENT(1, EVENT_DOUBLE)
#define KEY2_LONG         KEY_EVENT(1, EVENT_LONG_1S)

#define KEY3_CLICK        KEY_EVENT(2, EVENT_CLICK)
#define KEY3_DOUBLE       KEY_EVENT(2, EVENT_DOUBLE)
#define KEY3_LONG         KEY_EVENT(2, EVENT_LONG_1S)

extern uint32_t KeyValue, preKeyValue;

extern uint32_t KeyTask( void );
extern uint8_t  AssertKey( uint32_t key , uint32_t vaule );

uint16_t KEY_GetEvent(void);

#endif
