/**
***************************************************************************
* @file           : user.h
* @brief          : 用户通用头文件
* @Author		      : zhang13
* @attention      :
* 
* Copyright (c) 2024 Z13
****************************************************************************
*/

#ifndef _User_H_
#define _User_H_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <math.h>
#include <stdarg.h>
#include <time.h>
#include <ctype.h>

#include "stm32f1xx_hal.h"
#include "core_cm3.h"



//#include "adc.h"
//#include "tim.h"
#include "can.h"

#include "gpio.h"
//#include "usart.h"
#include "main.h"
#include "init.h"
#include "flash.h"
#include "IAP.h"

#include "delay.h"
#include "command.h"
#include "mycrc.h"
#include "ActionData.h"
#include "iwdg.h"
#include "crc.h"

#define PP_HTONS(x) ((((x) & 0xff) << 8) | (((x) & 0xff00) >> 8))
#define PP_NTOHS(x) PP_HTONS(x)
#define PP_HTONL(x) ((((x) & 0xff) << 24) | \
                     (((x) & 0xff00) << 8) | \
                     (((x) & 0xff0000UL) >> 8) | \
                     (((x) & 0xff000000UL) >> 24))
#define PP_NTOHL(x) PP_HTONL(x)
		
		
#define htons(x) PP_HTONS(x)
#define ntohs(x) PP_NTOHS(x)
#define htonl(x) PP_HTONL(x)
#define ntohl(x) PP_NTOHL(x)





#define LOG_NONE        0
#define LOG_START_INFO  1
#define LOG_NOMAL_INFO  2
#define LOG_DEBUG_INFO  3


#define UPDATA_DEVICE_INFO     // UPDATA_DEVICE_INFO;


/************** configurable items ********************/
#define LOG_LEVEL      LOG_NONE  // LOG_NOMAL_INFO  // LOG_DEBUG_INFO  //  LOG_START_INFO //

//log level
#if (LOG_LEVEL == LOG_DEBUG_INFO)
	#define DEBUGLOG   	  // LogPrint
	#define PRINT		    	// LogPrint
	#define BASIC_INFO		// LogPrint
	#define LOG						// print
#elif (LOG_LEVEL == LOG_NOMAL_INFO)
	#define DEBUGLOG(...) LogPrint 
	#define PRINT      		LogPrint
	#define BASIC_INFO    LogPrint	
#elif (LOG_LEVEL == LOG_START_INFO)
	#define DEBUGLOG(...)
	#define PRINT(...)
	#define BASIC_INFO		LogPrint
	#define LOG						LogPrint
#else //(LOG_LEVEL == LOG_NONE)
	#define DEBUGLOG(...)  
	#define PRINT(...)
	#define BASIC_INFO(...)
	#define LOG           printf
#endif




/* define print for app trace */
#define APP_TRACE(fmt, ...)  \
    do { \
        PRINT("%s|%03d :: ", __func__, __LINE__); \
        PRINT(fmt, ##__VA_ARGS__); \
        PRINT("%s", "\r\n"); \
    } while(0)


	


#endif
