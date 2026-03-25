/**
***************************************************************************
* @file           : Command.c
* @brief          : 命令解析功能模块
* @Author		      : rituals
* @attention      :
*
* Copyright (c) 2023 Z13
****************************************************************************
*/

#include "User.h"
#include "stm32f1xx_hal.h"

int16_t ang[16];
int16_t Acmd[16];
uint32_t Acnt = 0;

int16_t Adely[16];
MFingerData_t Frd[16];
MFingerData2_t Frd2[16];
uint16_t RevBytes = 0;                                     // 接收到的数量
uint16_t CheckOK = 0;
unsigned char iapbuf[ FMC_SECTOR_SIZE + MAXFRAME_UPGRADE ];

#define Rpop 1000    // NTC 10K上拉 10000/10 = 1000 


/***********************************************/
//           变量区
/***********************************************/
unsigned char CanRxLength;
unsigned char CanTxLength;

uint16_t RxCanId;
unsigned char Mute = 0;
int8_t  Action = 0,PreAction = -1, ActionBus = BUS_CAN;

// 升级文件大小--最后一页是校验页
uint32_t UpdatePackgeSize;    								// 由上位机告知舵机
uint32_t DataAddress = 0;
uint32_t ReciveDataSize = 0;    							// 由上位机告知舵机
uint16_t CountInPage = 0;
uint16_t FameNum = 0;                         // 帧号
uint16_t BagNum = 0;                          // 包号





//******************************************************************************
// 函数名称:  UartRecv
// 函数功能:  串口数据接收解析
// 输入参数:  
//   dat  -    数据对象首地址
//   len  -    数据长度
// 返回值:    无
//******************************************************************************
void UartRecv(uint8_t *dat, uint8_t len, uint8_t bus)
{
	  static uint8_t rcvsta = CMD_HEADER;
    static uint8_t RxIndex = 0;
    static uint8_t check = 0,pre_check;
    static Frame_t tcmd;
    static uint8_t *pdata = (uint8_t *)(&tcmd);

    while(len)
    {
        if( RxIndex == 0 ) check = *dat;
        else check += *dat;

        pdata[RxIndex++] = *dat++;

        switch ( rcvsta )
        {
            case CMD_HEADER :
                if( tcmd.head != 0xA5 ) RxIndex = 0;
                else rcvsta = CMD_ID;

                break;

            case CMD_ID   :
                if( RxIndex >= 3  ) rcvsta = CMD_LEN;

                break;

            case CMD_LEN   :
                if( tcmd.len > CMD_MAX_DAT_LEN  )
                {
                    rcvsta = CMD_HEADER;
                }
                else if( tcmd.len == 0 )
                {
                    tcmd.check = check;
                    rcvsta = CMD_CHECK;
                }
                else rcvsta = CMD_DATA;

                break;

            case CMD_DATA   :
                if( RxIndex >= (tcmd.len + 4)  )
                {
                    tcmd.check = check;
                    rcvsta = CMD_CHECK;
                }

                break;

            case CMD_CHECK   :
                if ( (tcmd.check == pdata[RxIndex - 1]) && (tcmd.id <= 15)  )
                {

										RxMessage[bus][ RxMessWrite[bus] ].Header.StdId = tcmd.id;
										RxMessage[bus][ RxMessWrite[bus] ].Header.DLC = tcmd.len;
										memcpy( RxMessage[bus][ RxMessWrite[bus] ].Data, tcmd.dat, tcmd.len );
										RxMessage[bus][ RxMessWrite[bus] ].check = tcmd.check;
										RxMessage[bus][ RxMessWrite[bus] ].bus = bus;
										RxMessWrite[bus] = (RxMessWrite[bus]+1)%RxMessLength;
                    
                }

                // 清除缓存内容,可以不清，为了安全还是清
                memset(&tcmd, 0, sizeof(Frame_t));
                RxIndex = 0;
                rcvsta = CMD_HEADER;
                break;

            default:
                RxIndex = 0;
                rcvsta = CMD_HEADER;
                break;

        }

        len--;
    }

}






/*********************************************************************
*@ Description: ModBus模块用户命令接收解析函数
* @param      :
		*dat - 源数据首地址
		len  - 有效数据长度，单位字节
* @return     : 无
*********************************************************************/
void MdBusRecv( uint8_t *dat, uint8_t len, uint8_t bus)
{
    static uint8_t rcvsta = CMD_HEADER;
    static uint8_t RxIndex = 0;
    static MdBusFrame_t tcmd;
    static uint8_t *pdata = (uint8_t *)(&tcmd);
    static uint32_t ticks;
		uint16_t check;

		if( AssertTime( ticks, 10 ) )
		{
			rcvsta = CMD_HEADER;
			RxIndex = 0;
			
//			atwi = 0;
			
		}
		
		ticks = HAL_GetTick();

    while(len)
    {
//				if( atwi < (MAX_AT_CMD_LEN -1) ) 
//				{
//					ATcmd[atwi] = *dat;
//					ATcmd[atwi+1]   = 0;
//					atwi++;
//				}
			
        pdata[RxIndex++] = *dat++;

        switch ( rcvsta )
        {
					
        case CMD_HEADER :
            if( RxIndex == 1 )
            {
                if( pdata[0] != 0x01 )
                    RxIndex = 0;
								else rcvsta = CMD_FUC;
            }
            else RxIndex = 0;
            break;
						
						
				case CMD_FUC :
            if( RxIndex == 2 )
            {
                if( pdata[1] == CMD_W )
								{
									rcvsta = CMD_DATA_W;
								}
								else if( pdata[1] == CMD_R )
								{
									rcvsta = CMD_DATA_R;
								}
								else if( pdata[1] == CMD_OTA ) 
								{
									rcvsta = CMD_DATA_OTA;
								}
								else if( pdata[1] == CMD_MW )
								{
									rcvsta = CMD_DATA_MW;
								}
								else
								{
									RxIndex = 0;
									rcvsta = CMD_HEADER;
								}
            }
            else 
						{
							RxIndex = 0;
							rcvsta = CMD_HEADER;
						}
            break;
						
						
				case CMD_DATA_W    : 
				case CMD_DATA_R    : 
					if( RxIndex == 6 )
					{
						tcmd.len = 8;
						rcvsta = CMD_CHECK;
					}
					break;
				
				case CMD_DATA_OTA  :
					if( RxIndex == 6 )
					{
						tcmd.len = htons(tcmd.ota_w.rnum) * 2 + 8 ;
						rcvsta = CMD_CHECK;
					}
					break;


				case CMD_DATA_MW  :
					if( RxIndex == 7 )
					{
						tcmd.len = tcmd.tx_mw.len + 7 + 2 ;
						rcvsta = CMD_CHECK;
					}
					break;					
					
					

						
        case CMD_CHECK   :
						if( RxIndex ==  tcmd.len )
						{
							check = crc16_modbus(pdata, RxIndex-2);
							if( check == ( (pdata[RxIndex-1]<<8) | pdata[RxIndex-2] ) )
							{
                tcmd.crc = check;
								tcmd.bus = 0;
								tcmd.len = RxIndex - 2;
								tcmd.tr  = HAL_GetTick();
								
//								BleRxMsg[BleRxWi] = tcmd;
//                BleRxWi = (BleRxWi+1)%BLE_FRAME_SIZE;
								
								if( (tcmd.cmd == CMD_MW) && (tcmd.dat[6] == 0xb2) )
								{
									Action = tcmd.dat[8];
									ActionBus = bus;
								}

								// 清除缓存内容,可以不清，为了安全还是清
								memset(&tcmd, 0, sizeof(MdBusFrame_t));
								RxIndex = 0;
								rcvsta = CMD_HEADER;
							}
						}
						else if(  RxIndex > MAX_DATA_LEN )
            {
							rcvsta = CMD_HEADER;
							RxIndex = 0;
            }
            break;

        default:
            RxIndex = 0;
            rcvsta = CMD_HEADER;
            break;

        }

        len--;
    }

}






//******************************************************************************
// 函数名称:  SetDevID
// 函数功能:  设置设备ID
// 输入参数:  
//   id  -    目标ID值
// 返回值:    无
//******************************************************************************
void SetDevID(uint8_t id)
{
//    BaseInfoCur.DevID = id;
//    UpdateDevBaseInfo();
//    UpdateDevAppInfo();
    SetNodeID( &hcan, id );
}

//******************************************************************************
// 函数名称:  GetVersion
// 函数功能:  得到设备软硬件版本
// 输入参数:
// 	buf           -  版本数据缓存首地址
// 返回值:    无
//******************************************************************************
void GetVersion(unsigned char *buf)
{
    strcat( (char *) buf, (char *)DevInfoCur.HardVersion);
    strcat( (char *) buf, (char *)DevInfoCur.SoftVerSion);
}


#if 0

//******************************************************************************
// 函数名称:  CheckRestart
// 函数功能:  检查是否需要重启
// 输入参数:  无
// 返回值:    无
//******************************************************************************
void CheckRestart(void)
{
    static uint32_t RestartCnt = 0;
    static uint8_t Restart = 0;

    if( BaseInfoCur.res == 0x55 )
    {
        if( Restart == 0 )
        {
            Restart = 1;
            RestartCnt = HAL_GetTick();
        }
        else if ( AssertTime( RestartCnt, 400 ) )
        {
            Restart = 0;
            NVIC_SystemReset();
        }
    }
}





//******************************************************************************
// 函数名称:  SendToBus
// 函数功能:  发送数据到总线
// 输入参数:
//  id  - 设备ID
//  *tx - 发送数据首地址
//  len - 发送数据长度
//  Bus - 发送总线
// 返回值:    无
//******************************************************************************
//void SendToBus( uint8_t id, uint8_t *tx, uint8_t len, uint8_t Bus )
//{
//	
//	
//	
//}



//******************************************************************************
// 函数名称:  GetTemperature
// 函数功能:  NTC温度计算
// 输入参数:  无
// 返回值:    温度值，单位 度
//******************************************************************************
int8_t  GetTemperature( void )
{
//    uint8_t i;
//    int8_t  temperature;
//    uint16_t Left, Right;
//    uint16_t T_N25 = 4095 * Ntc_Tab[0] / ( Ntc_Tab[0] + Rpop );
//    uint16_t T_P125 =  4095 * Ntc_Tab[165] / ( Ntc_Tab[165] + Rpop );

//    if ( TEMP > T_N25 )  temperature = -40;
//    else if ( TEMP < T_P125 )  temperature = 125;
//    else {
//        for( i = 0; i < sizeof( Ntc_Tab ) / sizeof( uint16_t ) - 1; i++ )
//        {
//            Left = 4095 * Ntc_Tab[i] / ( Ntc_Tab[i] + Rpop );
//            Right = 4095 * Ntc_Tab[i + 1] / ( Ntc_Tab[i + 1] + Rpop );
//            if( ( Left <= TEMP )  &&  (TEMP >= Right) ) break;
//        }
//        temperature = (int8_t)i - 40;
//    }
//    M1.Temper = temperature;

//    return temperature;

}




#endif





//****************************************************************************** 
// 函数名称:  DtaMapping
// 函数功能:  数据线性映射
// 输入参数:  
//  x    - 原始整型数据
//  ia   - 原始值a 
//  ib   - 原始值b
//  oa   - 映射值a
//  ob   - 映射值b
// 返回值:    x 值映射后的结果 
//******************************************************************************
int DtaMapping(int x, int ia, int ib, int oa, int ob)  
{  
		int ret, min, max;
	
		min = oa > ob ? ob : oa;
		max = oa > ob ? oa : ob;
	
    if (ia == ib) 
		{  
        // 防止除以零的错误
        return oa;  
    }  
  
    // 计算映射后的值  
    ret = (x - ia) * (ob - oa) / (ib - ia)  + oa;

		if( ret > max ) ret = max;
		else if( ret < min ) ret = min;
  
    return ret;  
}


//DevBaseInfo DevInfoCur;
//******************************************************************************
// 函数名称:  CommandParse
// 函数功能:  CAN命令解析
// 输入参数:
// 	Dat          -  命令数据首地址
//  Bus          -  数据总线，0-CAN1 , 1-CAN2 , 2-ECAT, 3 - 485
// 返回值:    无
//******************************************************************************
void CommandParse(unsigned char *Dat, uint8_t size, uint8_t Bus)
{
    static uint8_t upgrade_flen = 8; 
    char str[64] = "";
    char *pchar = str;
    uint8_t i = 0;
    uint32_t tempAddr;

    switch(*Dat)
    {
        // 1. 获取版本信息
        case CMD_UPGRADE_GET_VERSION:
            GetVersion((uint8_t *)str);
            CanTxLength = strlen(str);

            if(Bus == BUS_CAN)
            {
                i = 0;
                while(CanTxLength)
                {
                    if(CanTxLength > 6)
                    {
                        Dat[1] = i++;
                        memcpy(Dat + 2, pchar, 6);
                        SendToBus(RxCanId, Dat, 8, Bus);
                        CanTxLength -= 6;
                        pchar += 6;
                        // 注意：若在中断内执行，建议换成循环延时
                        for(volatile uint32_t d=0; d<8000; d++); 
                    }
                    else
                    {
                        Dat[1] = 0x80 + i;
                        memcpy(Dat + 2, pchar, CanTxLength);
                        SendToBus(RxCanId, Dat, CanTxLength + 2, Bus);
                        CanTxLength = 0;
                    }
                }
            }
            break;

        // 2. 升级开始
        case CMD_UPGRADE_START:
            if( Bus == BUS_CAN ) upgrade_flen = 8;
						else upgrade_flen = MAXFRAME_UPGRADE;

						upgrade_flen = (Dat[6] < upgrade_flen) ? Dat[6] : upgrade_flen;
						uint16_t val = (Dat[5] << 8) | Dat[4];

						if( (RxCanId != 0) && (val == UniqueKey16 )  )
						{
								DevInfoCur.AppUpgradeFlag = 1;
								UpdatePackgeSize = Dat[1] | (Dat[2] << 8) | (Dat[3] << 16);
								// DevInfoCur.UpgradeLen = UpdatePackgeSize;
								RevBytes = 0;
								CountInPage = 0;
								DataAddress = 0;
								ReciveDataSize = 0;

								CanTxLength = 5;
								*(Dat) = CMD_UPGRADE_START;
								*(Dat + 1) = 2;                 // Boot进入升级模式
								*(Dat + 2) = UniqueKey16;
								*(Dat + 3) = UniqueKey16 >> 8;
								*(Dat + 4) = upgrade_flen;
								SendToBus( RxCanId, Dat, CanTxLength, Bus );
							
							__HAL_CRC_DR_RESET(&hcrc);

                *(Dat + 1) = 4;  // 数控开始擦除
								SendToBus( RxCanId, Dat, CanTxLength, Bus );
								HAL_Delay(1);
								// 2. 调用封装好的擦除函数
								// APP_START_ADDRESS 建议定义为 0x08003000
								if (Boot_EraseAppRegion_Safe(0x08003000, UpdatePackgeSize) == HAL_OK)
								{
										// 3. 擦除成功，反馈给上位机：准备好接收数据包
										*(Dat + 1) = 5; 
										SendToBus(RxCanId, Dat, CanTxLength, Bus);
								}
								else
								{
										// 4. 擦除失败，报错
										*(Dat + 1) = 4; 
										SendToBus(RxCanId, Dat, CanTxLength, Bus);
								}
								
								HAL_Delay(1);

								CanTxLength = 0;
								CheckOK = 1;
						}
						else
						{
								CanTxLength = 5;
								*(Dat + 1) = 0;                     // 进入升级密码错
								*(uint16_t *)(Dat + 2) = UniqueKey16;
								*(Dat + 4) = upgrade_flen;
								CheckOK = 0;
						}
            break;

        // 3. 数据传输
        case CMD_UPGRADE_DATA:
            if( !CheckOK ) break;
						if( RevBytes >= FMC_SECTOR_SIZE )
						{
								FlashWriteBuff( APP_START_ADDRESS + CountInPage * FMC_SECTOR_SIZE, iapbuf, FMC_SECTOR_SIZE );
								CountInPage++;
								RevBytes -= FMC_SECTOR_SIZE;
								if( RevBytes )
									memcpy( iapbuf,iapbuf+FMC_SECTOR_SIZE,RevBytes );
						}

						DataAddress = (*( (uint32_t *)Dat )) >> 8; 

						if( DataAddress == ReciveDataSize )
						{
								// 分布计算CRC
								i = UpdatePackgeSize - ReciveDataSize > (upgrade_flen - 4) ? (upgrade_flen - 4) : (UpdatePackgeSize - ReciveDataSize);
								memcpy( iapbuf + RevBytes, Dat+4, i );
								ComputedCRC = HAL_CRC_Accumulate(&hcrc, (uint32_t *)(Dat + 4), i/4 );

								ReciveDataSize += (upgrade_flen - 4);
								RevBytes += (upgrade_flen - 4);
						}

            // 升级成功
						if( ReciveDataSize >= UpdatePackgeSize )
						{
								// 写入最后一小部分
								FlashWriteBuff( APP_START_ADDRESS + CountInPage * FMC_SECTOR_SIZE, iapbuf,RevBytes ); // (ReciveDataSize - CountInPage * FMC_SECTOR_SIZE)
						}

						// 发送下一帧数据请求
						*(uint32_t *)(Dat) = ReciveDataSize << 8;
						*Dat = CMD_UPGRADE_DATA;
						CanTxLength = 4;
            break;

        // 4. 结束校验
        case CMD_UPGRADE_END:
            ExpectedCRC = *(uint32_t *)(Dat + 1);
		//		ComputedCRC = HAL_CRC_Calculate(&hcrc,(uint32_t *)APP1_START_ADDRESS,UpdatePackgeSize)^0xFFFFFFFF;
		//    ComputedCRC = hcrc.Instance->DR ^ 0xffffffff;

						/* Check if the computed CRC matches the expected one */
						if ( ComputedCRC == ExpectedCRC )
						{
								// 新APP内容校验通过
								if( strcmp( (char *)DevInfoCur.HardVersion, ( (char *)APP_START_ADDRESS + (APP_CHECK_ADDRESS - APP_START_ADDRESS) + (DevInfoCur.HardVersion - &DevInfoCur.DevID) ) ) == 0 )
								{
										// 设置升级完成标志
										DevInfoCur.AppUpgradeFlag = 0;
										// DevInfoCur.AppIndex = 1;
										UpdateDevInfo();
										CanTxLength = 6;
										*(Dat + 1) = 0;
										*(uint32_t *)(Dat + 2) = ComputedCRC;
									
										// SendToBus( RxCanId ? RxCanId : DevInfoCur.DevID, Dat, CanTxLength, Bus );
										// DevInfoCur.res = 0x55;
										// HAL_Delay(1);
										// IapLoadApp(APP_START_ADDRESS); // 运行app
										// NVIC_SystemReset();
								}
								else  // 新APP内容校验不通过
								{
										CanTxLength = 6;
										*(Dat + 1) = 2;
										*(uint32_t *)(Dat + 2) = ComputedCRC;
								}
						}
						else // 重新升级数据
						{
								CanTxLength = 6;
								*(Dat + 1) = 1;
								*(uint32_t *)(Dat + 2) = ComputedCRC;
						}
            break;

        default:
            CanTxLength = 0;
            break;
    }

    if(CanTxLength > 0)
        SendToBus(RxCanId ? RxCanId : DevInfoCur.DevID, Dat, CanTxLength, Bus);
}

//*************************************************************************************************
// 函数名称:  Id_Transition
// 函数功能:  转换左右手id的电机位置
// 输入参数:  
//    id   - 当前id
//**************************************************************************************************
uint16_t Id_Transition(uint16_t id)
{
	if((id==0)||(id==3)||(id==6)||(id==9)||(id==12))
	{
		id+=1;
	}
	else if((id==1)||(id==4)||(id==7)||(id==10)||(id==13))
	{
		id-=1;
	}
	return id;
}



