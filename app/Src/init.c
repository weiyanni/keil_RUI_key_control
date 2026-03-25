/**
***************************************************************************
* @file           : init.c
* @brief          : 设备初始化模块
* @Author		      : zhang13
* @attention      :
*
* Copyright (c) 2021 Z13
****************************************************************************
*/


/*********************************************************************/
//                        头文件
/*********************************************************************/
#include "User.h"

uint8_t GotoRestart = 0;
uint32_t UniqueKey;
uint16_t UniqueKey16;


//Date_t date;
uint32_t UniCode;
const uint32_t UniqueDevID[3] = {0x1FFFF7E8,0x1FFFF7EC,0x1FFFF7F0};


//******************************************************************************
// 函数名称:  GetDevUniqueKey
// 函数功能:  读取设备唯一码
// 输入参数:  无
// 返回值:    无
//******************************************************************************
void GetDevUniqueKey(void)
{
	uint32_t Temp=0;
	uint8_t i;
	UniqueKey = 0;

	for (i=0;i<3;i++) 
	{
		Temp = *(uint32_t *)(UniqueDevID[i]);
		UniqueKey += Temp;
	}

	UniqueKey16 = (UniqueKey & 0xff) | ( (UniqueKey & 0xff0000)>>8 );
}




//******************************************************************************
// 函数名称:  BCD2HEX
// 函数功能:  bcd码转HEX
// 输入参数:  
//  bcd - 原BCD数据
// 返回值:    hex结果
//******************************************************************************
unsigned char  BCD2HEX (unsigned int bcd)
{
    unsigned char temp;
    temp = ((bcd >> 8) * 100) | ((bcd >> 4) * 10) | (bcd & 0x0f);
    return temp;
}




//******************************************************************************
// 函数名称:  HEX2BCD
// 函数功能:  HEX转BCD
// 输入参数:  
//  hex - 原hex数据
// 返回值:    BCD结果
//******************************************************************************
unsigned int HEX2BCD(unsigned char hex)
{
    unsigned int bcd_data;
    unsigned char temp;
    temp = hex % 100;
    bcd_data = ((unsigned int)hex) / 100 << 8;
    bcd_data = bcd_data | temp / 10 << 4;
    bcd_data = bcd_data | temp % 10;
    return bcd_data;
}



////******************************************************************************
//// 函数名称:  DateParse
//// 函数功能:  日期解析
//// 输入参数:  
////   d  - 日期数据地址
//// 返回值:    无
////******************************************************************************
//void DateParse(Date_t* d)
//{
//    sscanf(__DATE__, "%s %d %d", d->month, &d->d, &d->y );

//    if( strncmp(d->month, "Jan", 3) == 0 ) d->m = 1;        // 一月Jan，
//    else if( strncmp(d->month, "Feb", 3) == 0 ) d->m = 2;   // 二月Feb，
//    else if( strncmp(d->month, "Mar", 3) == 0 ) d->m = 3;   // 三月Mar，
//    else if( strncmp(d->month, "Apr", 3) == 0 ) d->m = 4;   // 四月Apr，
//    else if( strncmp(d->month, "May", 3) == 0 ) d->m = 5;   // 五月May，
//    else if( strncmp(d->month, "Jun", 3) == 0 ) d->m = 6;   // 六月Jun，
//    else if( strncmp(d->month, "Jul", 3) == 0 ) d->m = 7;   // 七月Jul，
//    else if( strncmp(d->month, "Aug", 3) == 0 ) d->m = 8;   // 八月Aug，
//    else if( strncmp(d->month, "Sep", 3) == 0 ) d->m = 9;   // 九月Sep，
//    else if( strncmp(d->month, "Oct", 3) == 0 ) d->m = 10;  // 十月Oct，
//    else if( strncmp(d->month, "Nov", 3) == 0 ) d->m = 11;  // 十一月Nov
//    else                                        d->m = 12; // 十二月Dec

//    d->v[1] = HEX2BCD(d->y - 2000);
//    d->v[2] = HEX2BCD(d->m);
//    d->v[3] = HEX2BCD(d->d);
//}




//******************************************************************************
// 函数名称:  DriveInit
// 函数功能:  设备用户功能初始化
// 输入参数:  无
// 返回值:    无
//******************************************************************************
void DriveInit( void )
{
		uint8_t i = 0;
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    BASIC_INFO("Hello Z13 \r\n");
    BASIC_INFO("Author    : Z13@rui \r\n");
    BASIC_INFO("Build Time: " __DATE__" @ " __TIME__ "\r\n");
		BASIC_INFO("Reset Val : %x \r\n",RCC->CSR );
		RCC->CSR |= RCC_CSR_RMVF;


    // 设备初始化
    DelayInit();

    // 得到当前设备的ID号
//    ReadDevBaseInfo();
//    ReadDevAppInfo();
//    ReadDevLogInfo();
//    Init_SystemData();

//		// BaseInfoCur.SoftVerSion[0] = 0x10;
//		BaseInfoCur.SoftVerSion[1] = date.v[1];
//		BaseInfoCur.SoftVerSion[2] = date.v[2];
//		BaseInfoCur.SoftVerSion[3] = date.v[3];

    // 开启CAN接口
    SetNodeID( &hcan, 1 );
		// SetCanBaudRate( &hcan, BaseInfoCur.BaudCan );
    HAL_CAN_Start(&hcan);
		

//		// 默认使用接收
//		for(i=0;i<UART_NUM;i++)
//		{
//			En485Tx( Xuart[i].huart, 0 );
//			HAL_UARTEx_ReceiveToIdle_DMA(Xuart[i].huart,Xuart[i].RxDmaBuff,UartRcvBufSize);
//		}

    // ChipReadRrotectionEnable();
    
    /*Configure GPIO pin Output Level */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10|GPIO_PIN_11, GPIO_PIN_RESET);

    /*Configure GPIO pins : PBPin PBPin */
    GPIO_InitStruct.Pin = GPIO_PIN_10|GPIO_PIN_11;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
	
    // 得置时间
    uwTick = 0;
}






//******************************************************************************
// 函数名称:  ChipReadRrotectionEnable
// 函数功能:  检测芯片是否开启flash读保护功能，若未开启，则自动开启芯片读保护，并重启
// 输入参数:  无
// 返回值:    无
//******************************************************************************
void ChipReadRrotectionEnable(void)
{
    FLASH_OBProgramInitTypeDef OBInit;
    HAL_FLASH_Unlock();
    HAL_FLASH_OB_Unlock();

    HAL_FLASHEx_OBGetConfig(&OBInit);

    if( OB_RDP_LEVEL_1  !=  OBInit.RDPLevel )
    {
        OBInit.RDPLevel = OB_RDP_LEVEL_1;
        HAL_FLASHEx_OBProgram(&OBInit);
        HAL_FLASH_OB_Launch();

        HAL_FLASH_OB_Lock();
        HAL_FLASH_Lock();

        NVIC_SystemReset();
    }

    HAL_FLASH_OB_Lock();
    HAL_FLASH_Lock();
}





//******************************************************************************
// 函数名称:  Init_SystemData
// 函数功能:  设备相关数据初始化配置
// 输入参数:  无
// 返回值:    无
//******************************************************************************
void Init_SystemData(void)
{
    GetDevUniqueKey();
}




//******************************************************************************
// 函数名称:  Factory_Reset
// 函数功能:  恢复出厂
// 输入参数:  无
// 返回值:    无
//******************************************************************************
void Factory_Reset( void )
{


}


//******************************************************************************
// 函数名称:  sys_reboot
// 函数功能:  软件复位
// 输入参数:  无
// 返回值:    无
//******************************************************************************
void sys_reboot( void )
{
    NVIC_SystemReset();
}



void sys_shutdown( void )
{
    __disable_irq();
    sys_reboot();
}

//******************************************************************************
// 函数名称:  Load_System_Mode_From_Flash
// 函数功能:  从Flash读取保存的模式
// 输入参数:  无
// 返回值:    读取到的模式 (如果是非法值则返回默认模式)
//******************************************************************************
SystemMode_t Load_System_Mode_From_Flash(void)
{
    // 直接通过指针读取 Flash 地址的数据
    uint32_t data = *(__IO uint32_t*)FLASH_SAVE_ADDR;

    // 检查读取到的数据是否有效
    // 0xFFFFFFFF 是 Flash 擦除后的默认状态，表示没有保存过数据
    // 或者数据超过了我们定义的模式范围
    if(data == 0xFFFFFFFF || data > MODE_STANDBY) // 假设 MODE_STANDBY 是最后一个枚举
    {
        return MODE_6_NORMAL_MOTOR; // 默认返回普通模式
    }
    
    return (SystemMode_t)data;
}

//******************************************************************************
// 函数名称:  Save_System_Mode_To_Flash
// 函数功能:  将当前模式保存到Flash最后一页
// 输入参数:  mode - 要保存的模式
// 返回值:    无
//******************************************************************************
void Save_System_Mode_To_Flash(SystemMode_t mode)
{
    // 1. 先读取当前Flash里的值，如果一样就不写了，保护Flash寿命
    if(Load_System_Mode_From_Flash() == mode)
    {
        return;
    }

    FLASH_EraseInitTypeDef EraseInitStruct;
    uint32_t PageError = 0;

    // 2. 解锁 Flash
    HAL_FLASH_Unlock();

    // 3. 配置擦除参数 (STM32F1 是按页擦除)
    EraseInitStruct.TypeErase   = FLASH_TYPEERASE_PAGES;
    EraseInitStruct.PageAddress = FLASH_SAVE_ADDR;
    EraseInitStruct.NbPages     = 1; // 擦除 1 页 (1KB)

    // 4. 执行擦除
    if (HAL_FLASHEx_Erase(&EraseInitStruct, &PageError) != HAL_OK)
    {
        // 擦除失败处理，可以在这里加打印
        HAL_FLASH_Lock();
        return;
    }

    // 5. 写入数据 (STM32F1 只能半字(16位)或字(32位)写入，这里用 32位)
    if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, FLASH_SAVE_ADDR, (uint32_t)mode) != HAL_OK)
    {
        // 写入失败处理
    }

    // 6. 上锁 Flash
    HAL_FLASH_Lock();
}
