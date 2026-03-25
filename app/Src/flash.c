/**
***************************************************************************
* @file           : flash.c
* @brief          : flash读写功能模
* @Author		  : zhanglf
* @attention      :
*
* Copyright (c) 2021 Z13
****************************************************************************
*/
#include "User.h"

extern void    FLASH_PageErase(uint32_t PageAddress);


// 1. 用于初始化设备的参数（强制存放在 Flash 的 0x0800F800）
#if defined __ARMCC_VERSION || __CC_ARM
    // Keil MDK 编译器环境
		const DevBaseInfo DevInfoInit __attribute__((section(".ARM.__at_0x08003400"))) =
#else
    // GCC 编译器环境 (如 STM32CubeIDE)
    const DevBaseInfo DevInfoInit __attribute__((section(".user_data"))) = 
#endif
{
    254,
    0,
    "Ecat2Canfd_",
    "V1.0.0.00000000",
    {0x20, 0x24, 0x09, 0x07},
    1000000,
    5000000,
    5000000,
    0,
    0
};

// 设备信息
DevBaseInfo DevInfoCur;

//*************************************************************************************************
// 函数名称:  FlashWriteNoCheck
// 函数功能:  对flash的不检查的写入
// 输入参数:
// 	WriteAddr		-	数据目标地址
// 	pBuffer			-	要写入的数据指针
// 	NumToWrite	-	要写入的字节数
// 返回值:  无
//**************************************************************************************************
void FlashWriteNoCheck(uint32_t WriteAddr, uint8_t *pBuffer, uint16_t NumToWrite)
{
    uint16_t i;
    // F1 必须以 16 位（2 字节）为单位写入
    for (i = 0; i < NumToWrite; i += 2)
    {
        // 将 8 位指针转为 16 位数据
        uint16_t data = *(uint16_t *)(pBuffer + i);
        while (HAL_OK != HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, WriteAddr + i, data));
    }
}
 

//*************************************************************************************************
// 函数名称:  FlashWriteBuff
// 函数功能:  flash写功能函数
// 输入参数:
// 	destination_address		-	数据目标地址
// 	buffer			-	要写入的数据指针
// 	length			-	要写入的字节数
// 返回值:  无
//**************************************************************************************************
void FlashWriteBuff( const uint32_t destination_address, uint8_t *const buffer,uint16_t length )
{

	uint16_t i;
	uint8_t FlashBuff[FMC_SECTOR_SIZE];
	uint32_t StartAddress = destination_address - destination_address%FMC_SECTOR_SIZE;
	uint16_t Offset = destination_address - StartAddress;
	uint8_t *pBuf = buffer;
	uint16_t remaindNum = length;

	HAL_StatusTypeDef status = HAL_ERROR;
	
		// 地址检查
    if( (destination_address < FMC_FLASH_BASE) || ( destination_address + length >= FMC_FLASH_END) || (length <= 0) ) 
		return;


  HAL_FLASH_Unlock();
    
	FLASH_EraseInitTypeDef EraseInitStruct;
	uint32_t PageError = 0;

	do {
			// 1. 读出一页 (F1 建议按 32 位读，效率高)
			for(i=0; i < FMC_SECTOR_SIZE; i += 4)
					*(uint32_t *)(FlashBuff+i) = *(uint32_t *)(StartAddress+i);

			// 2. 修改 Buffer 中的数据
			for (i=0; (i+Offset)<FMC_SECTOR_SIZE && i < remaindNum; i++)
					*(FlashBuff+Offset+i) = *(pBuf+i);

			// 3. 擦除这一页 (F1 特有配置)
			EraseInitStruct.TypeErase   = FLASH_TYPEERASE_PAGES;
			EraseInitStruct.PageAddress = StartAddress; // F1 直接传地址
			EraseInitStruct.NbPages     = 1;            // 一次擦一页
			
			if (HAL_FLASHEx_Erase(&EraseInitStruct, &PageError) != HAL_OK) {
					// 错误处理
					break; 
			}

			// 4. 写入数据
			FlashWriteNoCheck(StartAddress, FlashBuff, FMC_SECTOR_SIZE);
		
		// 为下一页做准备
		StartAddress +=  FMC_SECTOR_SIZE;
		remaindNum -= i;
		pBuf += i;
		Offset = 0;
		
	} while(remaindNum > 0);

	HAL_FLASH_Lock();

}



//*************************************************************************************************
// 函数名称:  FlashReadBuff
// 函数功能:  从FLASH中读指定长度数据
// 输入参数:
// 	source_address		-	数据源地址
// 	buffer			-	用于保护读取结果的数据指针
// 	length			-	要读取的字节数
// 返回值:  无
//**************************************************************************************************
void FlashReadBuff(const uint32_t source_address,uint8_t *const buffer,uint16_t length)
{
	uint16_t i;
	uint8_t Offset = 0;
	uint32_t StartAddress = source_address;
	uint16_t data;
	
	// 地址检测
	if( source_address + length > FMC_FLASH_END ) return;
	
	// 如果没有对16齐
	if( source_address & 1 ) 
	{
		Offset = 1;
		StartAddress = source_address-1;
	}
	
	// flash的操作要求16对齐 最小读写操作16个比特
	if ( Offset )
	{
		data = *(uint16_t *)(StartAddress);
		buffer[0] = data >> 8;
		StartAddress += 2;
	}
	 
	for ( i = 0; i < (length-Offset); i += 2) 
	{
		data = *(uint16_t *)(StartAddress+i);
		buffer[i+Offset] = (data & 0xFF);
		if ( (i+Offset) < (length - 1) )
		 buffer[i + Offset + 1] = (data >> 8);
	}
	
}



//*************************************************************************************************
// 函数名称:  UpdateDevInfo
// 函数功能:  更新设备信息到Flash区
// 输入参数:  无
// 返回值  :  无
//**************************************************************************************************
void UpdateDevInfo(void) {
	uint16_t i;
	uint8_t Temp = 0;
	
	for( i = 0; i < sizeof(DevBaseInfo)-1; i++ )
		Temp += *( (uint8_t *)(&DevInfoCur) + i );
	
	DevInfoCur.check = Temp;
	FlashWriteBuff( DEVICE_INFO_ADDRESS,(uint8_t *)(&DevInfoCur),sizeof(DevBaseInfo) );
}




//*************************************************************************************************
// 函数名称:  ReadDevInfo
// 函数功能:  从flash区下载设备信息，得到初始化信息
// 输入参数:  无
// 返回值  :  无
//**************************************************************************************************
void ReadDevInfo(void)
{
	uint16_t i;
	uint8_t Temp = 0;
	
	FlashReadBuff( DEVICE_INFO_ADDRESS,(uint8_t *)(&DevInfoCur),sizeof(DevBaseInfo) );
	for( i=0; i < sizeof(DevBaseInfo)-1; i++ )
		Temp += *( (uint8_t *)(&DevInfoCur)+i );
	
	// 数据不合法--更新数据
	if(  (DevInfoCur.check != Temp) ) // (CheckCfg(DevInfoCur.DevcfData) == false) ||
	{ 
		DevInfoCur = DevInfoInit;
	}
	
}













