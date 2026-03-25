#ifndef _flash_H_
#define _flash_H_

#include "stm32f1xx_hal.h"

#pragma pack(1)
typedef struct {
    unsigned char DevID;
    unsigned char AppUpgradeFlag;     // 升级标志：0-正常, 1-需升级
    unsigned char HardVersion[32];
    unsigned char SoftVerSion[32];
    unsigned char BuildTime[4];
    unsigned int  BaudRate_ctrl;
    unsigned int  BaudRate_data;
    unsigned int  RS485BaudRate;
    unsigned char StdCan;
    unsigned char check;
} DevBaseInfo;
#pragma pack()

extern const DevBaseInfo DevInfoInit;
extern DevBaseInfo DevInfoCur;  

//--- 物理边界 ---
#define FMC_FLASH_BASE       0x08000000
#define FMC_FLASH_END        0x08010000  // 按 64KB 计算
#define FMC_SECTOR_SIZE      1024

//--- 逻辑分区 ---
#define BOOT_SIZE            (12 * 1024) // 12KB Boot
#define APP_START_ADDRESS    (FMC_FLASH_BASE + BOOT_SIZE) // 0x08003000
#define APP_CHECK_ADDRESS    (APP_START_ADDRESS + 0x400)

//--- 数据存放 (从 Flash 末尾向前推) ---
// 放在最后两页，防止和 App 程序空间重叠
#define DEVICE_INFO_ADDRESS  (FMC_FLASH_END - FMC_SECTOR_SIZE)      // 0x0800FC00
#define DEVICE_LOG_ADDRESS   (DEVICE_INFO_ADDRESS - FMC_SECTOR_SIZE) // 0x0800F800

// 函数声明
void FlashWriteBuff(const uint32_t destination_address, uint8_t *const buffer, uint16_t length);
void FlashReadBuff(const uint32_t source_address, uint8_t *const buffer, uint16_t length);
void UpdateDevInfo(void);
void ReadDevInfo(void);
HAL_StatusTypeDef Boot_EraseAppRegion_Safe(uint32_t AppAddr, uint32_t DataSize);
#endif