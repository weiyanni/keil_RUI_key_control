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


int16_t ang[16];
int16_t Acmd[16];
uint32_t Acnt = 0;

int16_t Adely[16];
MFingerData_t Frd[16];
MFingerData2_t Frd2[16];
uint16_t RevBytes = 0;                                     // 接收到的数量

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

//******************************************************************************
// 函数名称:  firmwareUpgrade
// 函数功能:  CAN固件升级
// 输入参数:
// 	Dat          -  命令数据首地址
// 	size         -  命令数据长度
//  Bus          -  数据总线，0 CAN , 1 485
// 返回值:    无
//******************************************************************************
void firmwareUpgrade(unsigned char *Dat, uint8_t size, uint8_t Bus)
{
    static uint8_t upgrade_flen = MAXFRAME_UPGRADE;
    char str[64] = "";		
    char *pchar = str;
		MFingerData_t *pfd;
		uint32_t stemp;
		uint8_t *pdat = Dat;
		uint8_t j = 0,z;
		uint8_t i = RxCanId ? (RxCanId - DevInfoCur.DevID) : RxCanId;
    CanTxLength = 0;

	

        switch(*Dat)
        {
					
            // 回读指令地址的数据
//    case CMD_READ_CODE:
//        CanTxLength = 8;
//        FlashReadBuff( (*(uint32_t *)Dat) >> 8, Dat, 8 );
//        break;

            case CMD_UPGRADE_GET_VERSION:
                GetVersion( (uint8_t *)str );
                CanTxLength = strlen(str);

								if( Bus == BUS_CAN )
								{
									i = 0;
									while( CanTxLength )
									{
											if(  CanTxLength > 6 )
											{
													Dat[1] = i++;
													memcpy(Dat + 2, pchar, 6);
													SendToBus( RxCanId, Dat, 8, Bus );
													CanTxLength -= 6;
													pchar += 6;
													Delay_us(125);
											}
											else
											{
													Dat[1] = 0x80 + i;
													memcpy(Dat + 2, pchar, CanTxLength);
													SendToBus( RxCanId, Dat, CanTxLength + 2, Bus );
													CanTxLength = 0;
											}
									}
								}
								else
								{
									if( CanTxLength < 60 )
									{
											Dat[1] = 0x80;
											memcpy(Dat + 2, pchar, CanTxLength);
											CanTxLength += 2;
									}
								}
                break;

            // 更新 -- 直接应答
            case CMD_UPGRADE_START:

                upgrade_flen = (Dat[6] < MAXFRAME_UPGRADE) ? Dat[6] : MAXFRAME_UPGRADE;

                if( (RxCanId != 0) && (*(uint16_t *)(Dat + 4) == UniqueKey16 )  )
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
                    *(Dat + 1) = 1;                 // App进入升级模式
                    *(Dat + 2) = UniqueKey16;
                    *(Dat + 3) = UniqueKey16 >> 8;
                    *(Dat + 4) = upgrade_flen;

                    UpdateDevInfo();
                    SendToBus( RxCanId + 256, Dat, CanTxLength, Bus );
                    HAL_Delay(1);

//                    // 清除所有中断挂起标志
//										for (uint8_t i = 0; i < 8; i++) {
//												NVIC->ICER[i] = 0xFFFFFFFF;
//												NVIC->ICPR[i] = 0xFFFFFFFF;
//										}
//										HAL_RCC_DeInit(); // 释放时钟配置
										NVIC_SystemReset();
                    CanTxLength = 0;
                }
                else
                {
                    CanTxLength = 5;
                    *(Dat + 1) = 0;                 // 进入升级密码错
                    *(uint16_t *)(Dat + 2) = UniqueKey16;
                    *(Dat + 4) = upgrade_flen;
                }

                break;

            default:
								{ // 建议加上大括号，以便在 case 中定义局部变量
										uint8_t receivedCmd = *Dat; 
										// 此时 receivedCmd 就是触发 default 的那个未知命令码
										CanTxLength = 0;
									while(1)
									{}
								}
                break;
        }
				

    if( CanTxLength > 0 )
        SendToBus( RxCanId ? RxCanId + 256 : DevInfoCur.DevID + 256, pdat, CanTxLength, Bus );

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
void CommandParse(unsigned char *Dat, uint8_t size,uint8_t Bus)
{
    static uint8_t erase = 0;
    static uint8_t upgrade_flen = MAXFRAME_UPGRADE;
		static uint8_t log_flen = MAXFRAME;
	
    char str[64] = "";		
    char *pchar = str;
		MFingerData_t *pfd;
		uint32_t stemp;
		uint8_t *pdat = Dat;
		uint8_t j = 0,z;
//		uint8_t i = RxCanId ? (RxCanId - DevInfoCur.DevID) : RxCanId;
    CanTxLength = 0;
	
		CanTxLength = 0;

    switch(*Dat)
    {

		case 0xb0 :
				memcpy( ang, Dat+1, 30 );
				
				for( int i= 0; i<15; i++)
				{
					if( i % 3 == 2 ) 
					{
						switch(i)
						{
							case 2:
								Acmd[i] = ( Acmd[i] * 90  + DtaMapping(ang[i], -20, 20, -1000, 1000 ) * 10  ) / 100;
								break;
							
							case 5:
								Acmd[i] = ( Acmd[i] * 90  + DtaMapping(ang[i], -20, 10, -500, 500 ) * 10  ) / 100;
								break;
							
							case 8:
							case 11:
							case 14:
							default: 
								Acmd[i] = 0;
								break;
						}
					}
					else if( i % 3 == 1 ) 
					{
						Acmd[i] = ( Acmd[i] * 90  + DtaMapping(ang[i], 170, 140, 4095, 400 ) * 10  ) / 100;
					}
					else 
					{
						Acmd[i] = DtaMapping(ang[i], 170, 130, 4095, 1000 );
					}
				}
				Acnt += 30;
        break;
				
			case 0xb1 :
				memcpy( Acmd, Dat+1, 30 );
				Acnt += 30;
        break;
	
			
				
	 		// 设置动作
			case 0xb2 :
				CanTxLength = 0;
				Action = Dat[1];
				ActionBus = Bus;
        break;
				

				
		case 0xa0:
		case 0xa1:
		case 0xaa:
				if( Bus == BUS_CAN )
				{
						if( RxCanId > 0x100 )
						{
							int i = RxCanId - 0x100 - 1;
							if( i > 14 ) i = 14;
							memcpy( Frd[i].dat, Dat, 8 );
              
              Frd2[i].p = Frd[i].info.P;
              Frd2[i].v = Frd[i].info.V;
              Frd2[i].i = Frd[i].info.I;
              Frd2[i].f = Frd[i].info.F;
              
              if( Frd2[i].v > 2048 ) Frd2[i].v -= 4096;
              if( Frd2[i].i > 2048 ) Frd2[i].i -= 4096;
						}
				}
				break;
			

    default:
        CanTxLength = 0;
        break;
    }


    if( (CanTxLength > 0)  && (!Mute) )
        SendToBus( 1 + 256, Dat, CanTxLength, Bus );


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



