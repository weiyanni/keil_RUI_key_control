#ifndef __ACTION_DATA_H
#define __ACTION_DATA_H

#include <stdint.h> // 确保有 uint16_t 定义

// 使用 extern 告诉编译器：“这变量在别处定义了，你尽管用”
extern uint16_t ActionTab16[][16]; 
extern uint16_t ActionList16[][2];

// 之前定义的6电机数据也可以放这里声明
extern uint16_t ActionTab6[][6];
extern uint16_t ActionList6[][2];

extern uint16_t ActionTab6_extremity[][6];
extern uint16_t ActionList6_extremity[][2];

extern uint16_t ActionTab6_simpleness[][6];
extern uint16_t ActionList6_simpleness[][2];

extern uint16_t Get_ActionList_Size(void *ptr);

#endif