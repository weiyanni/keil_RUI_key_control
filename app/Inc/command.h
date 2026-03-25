/**
***************************************************************************
* @file           : Command.h
* @brief          : 命令解析功能模块
* @Author		      : rituals
* @attention      :
*
* Copyright (c) 2023 Z13
****************************************************************************
*/ 
 
#ifndef _Command_H_
#define _Command_H_

#include "stm32f1xx_hal.h"


#define ACK_SUCCEED 1
#define ACK_ERR     0



#define CMD_HEADER  0
#define CMD_ID      1
#define CMD_FUC     2
#define CMD_ADDR    3
#define CMD_LEN     4
#define CMD_DATA    5
#define CMD_DATA_W    6
#define CMD_DATA_MW   7
#define CMD_DATA_R    8
#define CMD_DATA_OTA  9

#define CMD_CHECK   	10

#define BUS_CAN  	0 
#define BUS_TTL   1 
#define BUS_485   2 
#define BUS_232   3


#define CMD_UPGRADE_GET_VERSION			0xF0	// 设备信息读取
#define CMD_UPGRADE_START				    0xF1	// 开始升级
#define CMD_UPGRADE_DATA				    0xF2	// 升级数据
#define CMD_UPGRADE_END					    0xF3	// 升级结束

#define CMD_READ_CODE               0XBF 


#define CMD_FUNC_TIME_SET						0xe8	// 设备校时
#define CMD_FUNC_ID_SET				  		0xe9	// ID设置
#define CMD_REQ_ID 									0xea  // 请求ID	
#define CMD_REQ_ID_ACK 							0xeb  // ID请求应答/ ID配置
#define CMD_MUTE	 									0xec  // 开启或退出指令静默
#define CMD_SET_UPDATE_RATE 				0xed  // 设置主动上报频率
#define CMD_UPDATE 									0xee  // 设备主动上报	
#define CMD_RECOVERY 								0xef  // 恢复出厂设置


#define CMD_FUC_LIGHT_CTRL1       0xa0   // 灯带控制（单色模式）	0xa0
#define CMD_FUC_LIGHT_CTRL2       0xa1   // 灯珠颜色值更新	0xa1
#define CMD_FUC_LIGHT_CTRL3       0xa2   // 灯珠颜色刷新	0xa2
#define CMD_FUC_WIGHT_SENSOR_ZERO 0xa3   // 重力传感数据归零	0xa3
#define CMD_FUC_GET_WIGHT1        0xa4   // 重力传感数据读取	0xa4
#define CMD_FUC_GET_WIGHT2        0xa5   // 重力传感数据读取	0xa5


#define MAXFRAME                    (8)
#define MAXFRAME_UPGRADE            (4+4)



#define CMD_HEAD 		    0xA5


#define CMD_DATA_START    4
#define CMD_MAX_DAT_LEN   64
#define CMD_MIN_FARME_LEN 5

#define MAX_DATA_LEN  210
#define CMD_W         0x06
#define CMD_MW        0x10
#define CMD_R         0x03
#define CMD_OTA			  0x48


#pragma pack(1)
#pragma anon_unions
typedef struct 
{
// "按如下格式对《嵌入式功能模块通信协议》进入可变长封包：
// |  1byte   |  2byte   |    1byte |     n byte |  1byte  |
// |  header  |    id    |    len   |    data[]  |  Check  |
// |  0xA5    |    x     |     n    |     ...    |   x     |"
	uint8_t head;   // 起始位 0xA5
	uint16_t id;    // id
	uint8_t len;    // 长度
	
	union{
		struct{
			uint8_t cmd;    
			uint16_t ang[ CMD_MAX_DAT_LEN/2 - 1 ];    
		};
		uint8_t dat[CMD_MAX_DAT_LEN];  // 数据内容
	};
	uint8_t check;
}Frame_t;
#pragma pack()


#pragma anon_unions
#pragma pack(1)
typedef struct
{
	uint8_t  id;   // 固定为0x01
	uint8_t  cmd;  // 06 pgn 
	
	union {				 // 大端格式
		struct{
			uint16_t addr;
			uint16_t v[ (MAX_DATA_LEN-2)/2 ];
		}tx_w;           // 发送写
		
		struct __attribute__((packed)){
			uint16_t addr_s;
			uint16_t addr_e;
			uint8_t  len;
			uint16_t v[ (MAX_DATA_LEN-6)/2 ];
		}tx_mw;  
		
		struct{
			uint16_t addr; // 要读寄存器起始地址
			uint16_t rnum; // 要读的寄存器个数
		}tx_r;           // 发送读
		
		
		struct{
			uint16_t addr;
			uint16_t v[ (MAX_DATA_LEN-2)/2 ];
		}rx_w;         // 应签写(原帧回复)
				
		struct __attribute__((packed)) {
			uint8_t size;
			uint16_t v[ (MAX_DATA_LEN-2)/2 ];
		}rx_r ;         // 应签读
		

		// | 寄存器地址 2字节 | 数据个数2字节   |                数据 2*N字节              |   CRC 2字节 |
		// |                  |                 |   数据包类型 2字节    数据包 2*(N-1)字节 |             |
		struct{
			uint16_t addr; // 寄存器起始地址
			uint16_t rnum; // 寄存器个数
			uint16_t type; // 数据类型
			uint16_t v[ (MAX_DATA_LEN-6)/2 ];
		}ota_w;           // OTA 指令
				

		struct __attribute__((packed)) {
			uint8_t type;  // 包属性1字节  
			uint8_t ack;   // 回复结果1字节  
			uint16_t addr;  // 寄存器地址2字节 
			uint16_t v[ (MAX_DATA_LEN-4)/2 ];
		}ota_r ;         // 应签读
		
		uint8_t  dat[MAX_DATA_LEN];
	};
	
	uint8_t  len;
	uint16_t crc;  // 小端格式，crc16-modbus,从id计算到dat
	uint8_t bus;   // 总线
	uint32_t tr;   // 接收时间
}MdBusFrame_t;
#pragma pack()



typedef struct
{
    uint64_t :8;          // 前面的CMD
    uint64_t status:8;    // 故障状态 ，0 表示无故障，异常详情：
													// 0 电机正常
													// 1 电机过温告警
													// 2 电机过温保护
													// 3 电机低压保护
													// 4 电机过压保护
													// 5 电机过流保护
													// 6 电机力矩保护
													// 7 电机熔丝位错保护
													// 8 电机堵转保护
													// ...
	
	
    uint64_t P:12;        // 当前位置，0-4095 对应 0到满行程
    uint64_t V:12;        // 当前速度，-2048~2047 单位 0.001行程/s
    uint64_t I:12;        // 当前电流，-2048~2047 单位 0.01A
    uint64_t F:12;        // 当前位置，0-4095 对应手指压力传感器Adc原始值
}MFingerInfo_t;


				
typedef struct
{
    uint64_t :8;           // 前面的CMD
    uint64_t Tp:16;        // 目标位置
    uint64_t Tv:16;        // 目标速度
	  uint64_t Tc:16;        // 目标电流
    uint64_t :  8;         // 保留
}MFingerCmd_t;



typedef union
{
	MFingerCmd_t  cmd;
	MFingerInfo_t info;
	uint8_t       dat[8];
}MFingerData_t;


typedef struct
{
  int p;
  int v;
  int i;
  int f;
}MFingerData2_t;



extern unsigned char  CanTxLength;
extern unsigned char  CanRxLength;
extern uint16_t  RxCanId;
extern int8_t   Action,PreAction,ActionBus;

extern int16_t ang[16];
extern int16_t Acmd[16];
extern uint32_t Acnt;

extern int16_t Adely[16];
extern MFingerData_t Frd[];
extern MFingerData2_t Frd2[];


void UartRecv(uint8_t *dat, uint8_t len, uint8_t bus);
void MdBusRecv( uint8_t *dat, uint8_t len, uint8_t bus);


// 得到软硬件版本号
extern void GetVersion(unsigned char *buf);

extern void firmwareUpgrade(unsigned char *Dat, uint8_t size, uint8_t Bus);
// 用户命令分析
extern void CommandParse(unsigned char *Dat, uint8_t size,uint8_t Bus);
extern void CheckRestart(void);
extern uint16_t Id_Transition(uint16_t id);
int DtaMapping(int x, int ia, int ib, int oa, int ob);


#endif
