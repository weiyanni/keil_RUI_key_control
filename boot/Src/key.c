/*********************************************************************
File name:      key.c
Author:         zhanglf
Version:        v1.0
Date:           2023.04.16
Description:    按键驱动
								
Others:         

History:        
*********************************************************************/


#include "User.h"

#define KEY_NUM          3     // 对应 gpio.c 中的 KEY1, KEY2, KEY3
#define DEBOUNCE_MS      20    // 消抖时间
#define LONG_PRESS_MS    1000  // 长按判定阈值
#define DOUBLE_CLICK_MS  300   // 双击判定间隔

// 内部状态定义
typedef enum {
    S_IDLE = 0,
    S_DEBOUNCE,
    S_PRESSING,
    S_WAIT_MULTI
} KeyState_t;

uint32_t KeyValue, preKeyValue;

uint16_t KEY_GetEvent(void)
{
    static KeyState_t state[KEY_NUM] = {S_IDLE};
    static uint32_t   ticks[KEY_NUM] = {0};
    static uint8_t    clicks[KEY_NUM] = {0};
    
    // 硬件映射数组
    static GPIO_TypeDef* Ports[KEY_NUM] = {KEY1_GPIO_Port, KEY2_GPIO_Port, KEY3_GPIO_Port};
    static uint16_t      Pins[KEY_NUM]  = {KEY1_Pin, KEY2_Pin, KEY3_Pin};

    for (uint8_t i = 0; i < KEY_NUM; i++)
    {
        // 读取引脚（假设按下为低电平 RESET）
        uint8_t is_pressed = (HAL_GPIO_ReadPin(Ports[i], Pins[i]) == GPIO_PIN_RESET);
        uint32_t now = HAL_GetTick();

        switch (state[i])
        {
            case S_IDLE:
                if (is_pressed) {
                    state[i] = S_DEBOUNCE;
                    ticks[i] = now;
                }
                break;

            case S_DEBOUNCE:
                if (now - ticks[i] >= DEBOUNCE_MS) {
                    if (is_pressed) state[i] = S_PRESSING;
                    else state[i] = S_IDLE;
                }
                break;

            case S_PRESSING:
                if (!is_pressed) { // 松开
                    uint32_t duration = now - ticks[i];
                    if (duration >= LONG_PRESS_MS) { // 判定为长按
                        state[i] = S_IDLE;
                        clicks[i] = 0;
                        return KEY_EVENT(i, (duration >= 3000 ? EVENT_LONG_3S : EVENT_LONG_1S));
                    } else { // 记录点击，进入连击等待
                        clicks[i]++;
                        ticks[i] = now;
                        state[i] = S_WAIT_MULTI;
                    }
                }
                break;

            case S_WAIT_MULTI:
                if (is_pressed) { // 在间隔内再次按下
                    state[i] = S_DEBOUNCE;
                    ticks[i] = now;
                } else if (now - ticks[i] >= DOUBLE_CLICK_MS) { // 超过间隔，结算点击
                    uint8_t final_evt = (clicks[i] >= 2) ? EVENT_DOUBLE : EVENT_CLICK;
                    state[i] = S_IDLE;
                    clicks[i] = 0;
                    return KEY_EVENT(i, final_evt);
                }
                break;
        }
    }
    return 0; // 无新事件发生
}

//******************************************************************************
// 函数名称:  KeyTask
// 函数功能:  按键事件检测任务
// 输入参数:  无
// 返回值:    无
//******************************************************************************
uint32_t KeyTask( void )
{
    uint32_t ret = 0;
    uint8_t i = 0;
    static uint8_t key_status[keynum] 		= {ekey_idle,ekey_idle};
    static GPIO_TypeDef* Port[keynum] 		= {KEY1_GPIO_Port,KEY2_GPIO_Port};     
    static uint32_t Pin[keynum]  					= {KEY1_Pin, KEY2_Pin};
    static uint8_t 	PinVal[keynum] 				= {1,1};
    static uint16_t TargetPinVal[keynum] 	= {GPIO_PIN_RESET,GPIO_PIN_RESET};
    static uint32_t ticks[keynum];
    static uint32_t First_tick;


    // 按键
    for( i = 0; i < keynum; i++)
    {
        PinVal[i] =  HAL_GPIO_ReadPin( Port[i], Pin[i] ); 
        switch( key_status[i] )
        {
        case ekey_idle:
            if( PinVal[i] == TargetPinVal[i] )      // 按下
            {
                ticks[i] = HAL_GetTick();
                key_status[i] = ekey_down;
            }
            break;

        case ekey_down:
            if( AssertTime( ticks[i], 10 ) )
            {
                if( PinVal[i] == TargetPinVal[i] )  // 延时按下
                {
                    key_status[i] = ekey_up;
                }
                else key_status[i] = ekey_idle;
            }
            break;

        case ekey_up:
            if( PinVal[i] != TargetPinVal[i] )       // 松开
            {
                if( AssertTime( ticks[i], 10000 ) )
                {

                }
                else if( AssertTime( ticks[i], 5000 ) )
                {
                    ret |= KEY_LONG_5S_D0 << (i * 4);
                }
                else if( AssertTime( ticks[i], 3000 ) )
                {
                    ret |= KEY_LONG_3S_D0 << (i * 4);
                }
                else if( AssertTime( ticks[i], 1000 ) )
                {
                    ret |= KEY_LONG_1S_D0 << (i * 4);                  
                }
                else
                {
                    ret |= EKY_SHORT_D0 << (i * 4);
                }
								
                // ret |= 1 << (i * 4);                      // 只要手松开，就可以动作。
                key_status[i] = ekey_idle;
            }
            else if( AssertTime( ticks[i], 5000 ) )          // 如果没有松开
            {
                ret |= KEY_LONG_5S_D0 << (i * 4);
                key_status[i] = ekey_idle;
            }
            break;
        default:
            break;
        }
    }



    // 用于调试观察最近一个有效的安键
    if( ret ) preKeyValue = ret;
    return ret;


}



uint8_t AssertKey( uint32_t key, uint32_t vaule )
{
    return ((key & vaule) == vaule);
}




