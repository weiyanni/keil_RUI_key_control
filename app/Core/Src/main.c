/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "can.h"
#include "iwdg.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "user.h"
#include <math.h> // 添加 math.h 头文件

#define MAX_MOTOR_NUM 16  // 定义系统支持的最大电机数
// 定义 M_PI 常量（如果未定义）
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

MFingerData_t fda[16];
MFingerData_t fdb[16];
// CAN总线常用指令集
// 0xa0: 读取电机状态指令 (用于错误检测)
uint8_t reading_status[8] = {0xa0, 0}; 
// 0xeb: 重启电机指令 (用于故障恢复)
uint8_t restart[8] = {0xeb, 0};        

// =============================================================
// 2. 运动控制参数 (可调节灵巧手动作的快慢与平滑度)
// =============================================================
uint16_t base_speed = 2100;     // 运动峰值速度 (正弦速度曲线的最高点)
uint16_t min_speed = 1200;      // 起始和结束时的最低速度 (防止启动/停止抖动)
uint16_t max_step_size = 100;   // 单次插补的最大位置增量 (决定最快能动多快)
uint16_t min_step_size = 10;    // 单次插补的最小位置增量
uint16_t step_duration2 = 10;   // 插补周期：每 10ms 发送一次控制指令

// =============================================================
// 3. 动作序列逻辑变量
// =============================================================
// 当前正在执行 ActionList6 数组中的第几个动作
// 改变这个值(例如通过按键)可以切换灵巧手的姿态
uint16_t current_action_index = 0; 

// =============================================================
// 4. 实时运动状态变量 (插补算法核心)
// =============================================================
// 记录6个电机当前的实时目标位置 (正在向终点移动的过程中)
int16_t current_positions[16] = {0}; 

// 记录本次动作开始前，电机所在的起始位置 (用于计算进度百分比)
int16_t start_positions[16] = {0};   

// 记录每个电机的运动进度 (0.0 ~ 1.0)
// 用于生成正弦速度曲线：sin(progress * PI)
static float motor_progress[16] = {0};      

// 动态计算出的每个电机的步长
// 算法会根据每个电机需要移动的总距离，自动调整步长，确保6个电机"同时到达"终点
static uint16_t motor_step_sizes[16] = {0}; 

// 标志位：当前动作的参数是否已经计算过？
// false: 需要调用 InitMovementParameters() 计算步长
// true:  正在运动中，无需重新计算
static bool movement_initialized = false;  

// 记录上一次发送CAN指令的时间戳 (用于控制 step_duration2 频率)
static uint32_t last_send_time2[16] = {0}; 

// 临时变量：存储从 ActionTab6 查表得到的终点目标位置
int16_t target_position;

// =============================================================
// 5. 错误检测与自动恢复机制变量
// =============================================================
static uint32_t recovery_start_time = 0;     // 记录发现故障的时间点
static uint8_t  recovery_in_progress = 0;    // 标志位：1=正在等待恢复，0=正常
static uint8_t  error_detected = 0;          // 标志位：1=检测到电机报错
static uint32_t last_status_check_time = 0;  // 上次查询电机状态的时间 (避免查询太频繁占总线)

// =========================================================
// 6. 使用一级指针 + 宽度变量
// =========================================================

// 1. 动作表指针：强制转换为 (uint16_t *)，丢失二维信息，由程序手动计算
uint16_t *pCurrentActionTab = (uint16_t *)ActionTab6; 

// 2. 动作列表指针：保持不变 (假设 ActionList16 也是 [][2] 格式)
uint16_t (*pCurrentActionList)[2] = ActionList6;

// 3. 关键变量：记录当前是 6 电机还是 16 电机
uint8_t current_motor_num = 6; 

// 4. 当前列表长度
uint16_t current_list_size = 0;

// 定义当前模式变量
SystemMode_t current_sys_mode = MODE_6_NORMAL_MOTOR;

// 定义闪烁间隔 (单位: ms)
#define BLINK_ALWAYS_ON  0     // 0 代表常亮
#define BLINK_FAST_MS    200   // 快闪：0.4秒闪1次
#define BLINK_NORMAL_MS  500   // 慢闪：1秒闪1次
#define BLINK_SLOW_MS    1000  // 长闪：2秒闪1次

// LED 计时变量
static uint32_t led_tick = 0;
uint32_t z1;

// -------------------------------------------------------------
// 函数声明
// -------------------------------------------------------------
void InitMovementParameters(void); // 运动插补初始化函数

/**
 * @brief  1. 用户硬件与参数初始化
 * 负责初始化驱动、CAN数据结构，并让电机进入位置电流混合模式。
 */
void User_Init_Config(void)
{
    DriveInit(); // 底层驱动初始化
		current_list_size = Get_ActionList_Size(ActionList6);

    // 配置CAN数据头：0xef 0x01 是控制指令帧头
    fda[0].dat[0] = 0xef;
    fda[0].dat[1] = 0x01;
    
    // 【修改点1】发送空指令：范围扩大到 MAX_MOTOR_NUM (16)
    // 即使当前只接了6个电机，向不存在的ID发送CAN消息通常也是安全的（只是没人应答）
    // 这样能确保如果接了16个电机，所有电机都能收到唤醒指令
    for (int i = 0; i < MAX_MOTOR_NUM; i++) {
        SendToBus(i + 1, fda[0].dat, 2, BUS_CAN);
    }

    // 初始化为位置-电流混合控制模式
    fda[0].dat[0] = 0xaa; // 模式设置指令
    fda[0].cmd.Tp = 0;
    fda[0].cmd.Tv = 1000;
    fda[0].cmd.Tc = 1000; // 默认力矩限制

    // 【修改点2】结构体复制：必须覆盖所有 16 个电机
    // 如果这里只循环 6 次，那么 fda[6]~fda[15] 的模式将未定义
    // 导致切换到 16 电机动作组时，后 10 个电机无法工作       
    for(int i = 0; i < MAX_MOTOR_NUM; i++) {
        fda[i] = fda[0];
        fdb[i] = fda[0];
    }

    HAL_Delay(2000); // 延时3秒，等待电机上电稳定
    Action = 0;      // 内部状态复位

		//上电时加载上次保存的模式
    SystemMode_t saved_mode = Load_System_Mode_From_Flash();
    
    // 如果读取到的模式不是默认的，就切换过去
    Switch_System_Mode(saved_mode);
		
    // 预先计算第一个动作的运动参数
    InitMovementParameters();
		
		ReadDevInfo();
}

/**
 * @brief  2. 错误检测与自动恢复任务
 * @return 0: 系统正常; 1: 处于故障或恢复中(应暂停运动)
 */
uint8_t Task_Error_Recovery(void)
{
	uint8_t all_status_cleared = 1;

	// 【修改点1】遍历范围改为变量 current_motor_num
	// 这样切换到16电机模式时，会自动检查所有电机的状态
	for(int i = 0; i < current_motor_num; i++) {
			// Frd[i].info.status 是CAN中断接收到的电机状态回传
			// 0x04 通常表示正常运行，其他值可能表示过热、过流等故障
			if(Frd[i].info.status && (Frd[i].info.status != 0x04)) {
					error_detected = 1;
					all_status_cleared = 0;
					
					// 如果是首次发现故障，记录当前时间，开始计时
					if (!recovery_in_progress) {
							recovery_start_time = HAL_GetTick();
							recovery_in_progress = 1; // 进入恢复模式
					}
			}
	}

	// 如果处于恢复模式
	if (recovery_in_progress) {
			// 如果故障已自行消失 (all_status_cleared == 1)
			if (all_status_cleared) {
					// 且持续时间超过 60秒 (60000ms)，则执行重启逻辑
					if ((HAL_GetTick() - recovery_start_time) >= 60000) {
							
							// 【修改点2】重启指令也改为发送给 current_motor_num 个电机
							for (int i = 0; i < current_motor_num; i++) {
									SendToBus(i + 1, restart, 1, BUS_CAN); 
							}
							
							HAL_Delay(10000);         // 重启后等待10秒
							recovery_in_progress = 0; // 退出恢复模式
							error_detected = 0;       // 清除错误标志
							return 0;                 // 恢复完成，返回正常
					}
			} 
			
			// 在故障期间，每隔1秒查询一次状态，确认故障是否还在
			if ((HAL_GetTick() - last_status_check_time) >= 1000) {
					
					// 【修改点3】查询状态也覆盖当前模式下的所有电机
					for (int j = 0; j < current_motor_num; j++) {
							SendToBus(j + 1, reading_status, 1, BUS_CAN);
							HAL_Delay(10); // 小延时防止总线拥堵
					}
					last_status_check_time = HAL_GetTick();
			}
			return 1; // 仍在故障中，返回 1
	}

	return 0; // 系统一切正常
}

/**
 * @brief  3. 运动控制核心任务
 * 负责计算插补轨迹，生成正弦速度曲线，并发送控制指令。
 */
void Task_Motion_Control(void)
{
	uint32_t current_time = HAL_GetTick();
	bool all_motors_done = true;
	static uint32_t all_done_timestamp = 0;

	if (!movement_initialized) {
			InitMovementParameters();
	}

	// 获取当前动作组的行号
	uint16_t action_row = pCurrentActionList[current_action_index][0];

	// 遍历当前数量的电机 (6 或 16)
	for (int i = 0; i < current_motor_num; i++) 
	{
			// 【关键】访问方式修改
			target_position = pCurrentActionTab[action_row * current_motor_num + i];

			if (current_time - last_send_time2[i] >= step_duration2) 
			{
					last_send_time2[i] = current_time;

					if (current_positions[i] != target_position) 
					{
							all_motors_done = false;

							// 插补逻辑 (保持不变)
							if (current_positions[i] < target_position) {
									current_positions[i] += motor_step_sizes[i];
									if (current_positions[i] > target_position) current_positions[i] = target_position;
							} else {
									current_positions[i] -= motor_step_sizes[i];
									if (current_positions[i] < target_position) current_positions[i] = target_position;
							}

							// 速度计算
							int32_t total_distance = abs(target_position - start_positions[i]);
							int32_t moved_distance = abs(current_positions[i] - start_positions[i]);
							if (total_distance > 0) motor_progress[i] = (float)moved_distance / total_distance;
							else motor_progress[i] = 1.0f;

							fda[i].cmd.Tv = min_speed + (base_speed - min_speed) * sin(motor_progress[i] * M_PI);
							fda[i].cmd.Tp = current_positions[i];
							fda[i].cmd.Tc = 1000;

							SendToBus(i + 1, fda[i].dat, 7, BUS_CAN);
					}
			}
	}

	// 双重检查
	for (int i = 0; i < current_motor_num; i++) {
			// 【关键】访问方式修改
			if (current_positions[i] != pCurrentActionTab[action_row * current_motor_num + i]) {
					all_motors_done = false;
					break;
			}
	}

	// 动作切换逻辑 (保持不变)
	if (all_motors_done) {
			if (all_done_timestamp == 0) {
					all_done_timestamp = current_time;
			} else if (current_time - all_done_timestamp >= 200) {
					current_action_index = (current_action_index + 1) % current_list_size; // 使用变量取余
					
					for (int i = 0; i < current_motor_num; i++) {
							start_positions[i] = current_positions[i];
					}
					
					all_done_timestamp = 0;
					movement_initialized = false;
			}
	} else {
			all_done_timestamp = 0;
	}
}

/**
 * @brief  4. CAN 数据包解析任务
 * 处理从上位机或其他设备发来的CAN指令。
 */
void Task_CAN_Process(void)
{
    // 轮询4个接收缓冲区
    for(int i = 0; i < 4; i++) {
        // 如果读指针 != 写指针，说明有新数据
        if(RxMessRead[i] != RxMessWrite[i]) {
            RxCanId = RxMessage[i][RxMessRead[i]].Header.StdId; // 获取CAN ID
            CanRxLength = RxMessage[i][RxMessRead[i]].Header.DLC; // 获取数据长度
            
						if( RxCanId == 254 )
						{
							// 调用 command.c 中的解析函数处理数据
							firmwareUpgrade(RxMessage[i][RxMessRead[i]].Data, CanRxLength, i);
						}
            else
						{
							//CommandParse(RxMessage[i][RxMessRead[i]].Data, CanRxLength, i);
						}
            
            // 移动读指针 (环形缓冲区)
            RxMessRead[i] = (RxMessRead[i] + 1) % RxMessLength;
        }
    }
}

// ------------------------------------------------------------------
// 辅助函数：初始化运动参数 (计算同步步长)
// 确保所有电机无论距离远近，都能在同一时间到达终点 (协调运动)
// ------------------------------------------------------------------
void InitMovementParameters(void)
{
    int32_t max_distance = 0;
    
    // 获取当前动作组的行号 (Row Index)
    uint16_t action_row = pCurrentActionList[current_action_index][0];

    // 1. 扫描所有电机 (使用变量 current_motor_num)
    for (int i = 0; i < current_motor_num; i++) 
    {
        // 【关键】手动计算二维数组偏移：行号 * 列宽 + 列号
        target_position = pCurrentActionTab[action_row * current_motor_num + i];
        
        int32_t distance = abs(target_position - start_positions[i]);
        if (distance > max_distance) max_distance = distance;
    }
    
    if (max_distance == 0) {
        movement_initialized = true;
        for (int i = 0; i < current_motor_num; i++) motor_progress[i] = 1.0f;
        return;
    }
    
    // 2. 计算步长
    for (int i = 0; i < current_motor_num; i++) 
    {
        // 同样的访问方式
        target_position = pCurrentActionTab[action_row * current_motor_num + i];
        
        int32_t distance = abs(target_position - start_positions[i]);
        
        if (distance == 0) {
            motor_step_sizes[i] = 0;
            motor_progress[i] = 1.0f;
        } else {
            motor_step_sizes[i] = (distance * max_step_size + max_distance - 1) / max_distance;
            if (motor_step_sizes[i] < min_step_size) motor_step_sizes[i] = min_step_size;
            if (motor_step_sizes[i] > max_step_size) motor_step_sizes[i] = max_step_size;
            motor_progress[i] = 0.0f;
        }
    }
    movement_initialized = true;
}

/**
* @brief  特定通信方式控制任务 (16电机)
 * 逐个电机发送，硬延时控制
 */
void Task_Legacy_Protocol_Control(void)
{
    // 静态变量，保持函数调用间的状态
    static uint8_t z = 0;       // 当前发送指令的电机索引 (0-15)
    static uint16_t j = 0;      // 延时计数器
    static uint16_t n = 0;      // ActionList 索引
    static uint32_t last_legacy_check_time = 0; // 内部的状态查询计时

    // 1. 初始化扭矩参数 (对应 snippet 中的 default case)
    // 注意：这里仅设置参数，实际发送在下方
    for(int i = 0; i < 16; i++)
    {
        fda[i].cmd.Tv = 1000;
        fda[i].cmd.Tc = 200; 
    }

    // 2. 核心控制逻辑
    // 只要进入这个函数，说明外部 Task_Error_Recovery 已确认无故障 (!error_detected)
    // 且不在恢复中 (!recovery_in_progress)
    
    // 检查动作是否发生变化 (PreAction != Action)
    if (PreAction != Action)
    {
        // 设置当前电机 z 的目标位置
        // 使用 ActionTab16 
				if(current_sys_mode == MODE_16_RIGHT_MOTOR)
				{
					z1=Id_Transition(z);
					fda[z].cmd.Tp = ActionTab16[Action][z1];
				}
				else
				{
					fda[z].cmd.Tp = ActionTab16[Action][z];
				}
         
        
        // 发送 CAN 指令
        SendToBus(z + 1, fda[z].dat, 7, BUS_CAN);
        
        // 索引切换到下一个电机
        z = (z + 1) % 16;
        
        // 延时/步进计数增加
        j++;

        // 检查当前步骤是否执行完毕 (依赖 ActionList6 的第二列作为延时/次数)
        // 注意：确保 ActionList6 的第二列有非零数据，否则切换极快
        if(j >= ActionList16[n][1])
        {
            j = 0;
            z = 0; // 重置电机索引
            PreAction = Action; // 标记当前动作已完成
            
            // 切换到动作列表的下一行
            n = (n + 1) % Get_ActionList_Size(ActionList16); // 计算行数
            Action = ActionList16[n][0]; // 加载下一个动作 ID
        }
    }
    else
    {
        // 3. 空闲/动作完成时的状态查询逻辑
        uint32_t current_time = HAL_GetTick();

        // 每隔 1000ms 轮询一次所有电机状态
        if ((current_time - last_legacy_check_time) >= 1000)
        {
            for (int k = 0; k < 16; k++)
            {
                SendToBus(k + 1, reading_status, 1, BUS_CAN); 
                HAL_Delay(10); // 阻塞式延时 (Snippet 原逻辑)
            }
            last_legacy_check_time = current_time;
        }
    }
}

/**
 * @brief  切换系统运行模式并更新指示灯
 * @param  mode: 目标模式
 */
void Switch_System_Mode(SystemMode_t mode)
{
    // 1. 更新全局模式变量
    current_sys_mode = mode;
    Save_System_Mode_To_Flash(mode);
	
    // 2. 熄灭所有灯 (先复位)
    HAL_GPIO_WritePin(GPIOA, LED1_Pin | LED2_Pin | LED3_Pin, LED_OFF);

		// 3. 重置闪烁计时器 (让新模式的闪烁立即从头开始，体验更好)
    led_tick = HAL_GetTick();
	
    // 4. 根据模式执行逻辑
    switch (mode)
    {
        case MODE_6_NORMAL_MOTOR:
            // --- 切换到 6 电机参数 ---
            pCurrentActionTab  = (uint16_t *)ActionTab6;
            pCurrentActionList = ActionList6;
            current_motor_num  = 6;
            current_list_size  = Get_ActionList_Size(ActionList6);
            break;
				
				 case MODE_6_EXTREMITY_MOTOR:
        // --- 切换到 6 电机参数 ---
            pCurrentActionTab  = (uint16_t *)ActionTab6_extremity;
            pCurrentActionList = ActionList6_extremity;
            current_motor_num  = 6;
            current_list_size  = Get_ActionList_Size(ActionList6_extremity);
            break;
								
				case MODE_6_SIMPLENESS_MOTOR: 
						base_speed = 2100;     // 运动峰值速度 (正弦速度曲线的最高点)
						min_speed = 1200;      // 起始和结束时的最低速度 (防止启动/停止抖动)
            // --- 切换到 6 电机参数 ---
            pCurrentActionTab  = (uint16_t *)ActionTab6_simpleness;
            pCurrentActionList = ActionList6_simpleness;
            current_motor_num  = 6;
            current_list_size  = Get_ActionList_Size(ActionList6_simpleness);
            break;

        case MODE_16_LEFT_MOTOR:
            // --- 切换到 16 电机参数 ---
						for(int i = 0; i < 16; i++)
						{
							fda[i].cmd.Tv = 1000;
							fda[i].cmd.Tc = 200;
						}
            pCurrentActionTab  = (uint16_t *)ActionTab16;
            break;
        case MODE_16_RIGHT_MOTOR:
            // --- 切换到 16 电机参数 ---
						for(int i = 0; i < 16; i++)
						{
							fda[i].cmd.Tv = 1000;
							fda[i].cmd.Tc = 200;
						}
            pCurrentActionTab  = (uint16_t *)ActionTab16;
            break;   
        case MODE_STANDBY:
            // 可以在这里停止所有电机输出
            break;
    }

    // 4. 公共复位逻辑 (切换模式后重置动作索引)
    current_action_index = 0;
    movement_initialized = false;
    
    // 更新起始位置 (防止电机跳变)
    for (int i = 0; i < 16; i++) { // 使用最大数组大小
        start_positions[i] = current_positions[i];
    }
}

void key_switch_mode(void)
{
	// 关键：一行代码获取事件，使用预定义的宏判断
	switch (KEY_GetEvent())
	{
		/* 按键 1 的功能 */
		case KEY1_CLICK:
				// 如果当前是普通模式 -> 切到极限模式
				if (current_sys_mode == MODE_6_NORMAL_MOTOR) 
				{
						Switch_System_Mode(MODE_6_EXTREMITY_MOTOR);
				}
				// 如果当前是极限模式 -> 切到简单模式
				else if (current_sys_mode == MODE_6_EXTREMITY_MOTOR) 
				{
						Switch_System_Mode(MODE_6_SIMPLENESS_MOTOR);
				}
				// 如果是简单模式(或处于16电机等其他模式) -> 切回普通模式
				else 
				{
						Switch_System_Mode(MODE_6_NORMAL_MOTOR);
				}
        break;
				
		case KEY1_DOUBLE:
				//Switch_System_Mode(MODE_6_EXTREMITY_MOTOR);
				break;
				
		case KEY1_LONG:
				//Switch_System_Mode(MODE_6_SIMPLENESS_MOTOR);
				break;

		/* 按键 2 的功能 */
		case KEY2_CLICK:
			// 切换到16电机的动作组
				if (current_sys_mode == MODE_16_LEFT_MOTOR) 
				{
						Switch_System_Mode(MODE_16_RIGHT_MOTOR);
				}
				// 如果当前是极限模式 -> 切到简单模式
				else
				{
						Switch_System_Mode(MODE_16_LEFT_MOTOR);
				}
				break;
		
		case KEY2_DOUBLE:

				break;	
		
		case KEY2_LONG:
				// 执行紧急停止或复位逻辑
				break;
		
		/* 按键 3 的功能 */
		case KEY3_CLICK:
				Switch_System_Mode(MODE_STANDBY);
				// 重置一些必要的全局变量，确保新逻辑开始时状态正确
				Action = 0; 
				PreAction = -1; // 强制触发动作更新
				break;
		
		case KEY3_DOUBLE:

				break;
		
		case KEY3_LONG:
				// 执行紧急停止或复位逻辑
				break;
		
		default:
				break;
	}
}

void Task_LED_Process(void)
{
    uint32_t interval = BLINK_NORMAL_MS; // 默认间隔
    GPIO_TypeDef* target_port = GPIOA;   // 默认端口
    uint16_t target_pin = LED1_Pin;      // 默认引脚
    
    // 1. 根据当前模式，决定闪烁频率和操作哪个灯
    switch (current_sys_mode)
    {
        case MODE_6_NORMAL_MOTOR:
            // 模式1：常亮
            interval = BLINK_ALWAYS_ON;
            target_port = GPIOA;
            target_pin = LED1_Pin;
            break;

        case MODE_6_EXTREMITY_MOTOR:
            // 模式2：LED1 慢闪 (500ms)
            interval = BLINK_NORMAL_MS;
            target_port = GPIOA;
            target_pin = LED1_Pin;
            break;
				case MODE_6_SIMPLENESS_MOTOR:
            // 模式3：LED1 快闪 (200ms) 
            interval = BLINK_FAST_MS;
            target_port = GPIOA;
            target_pin = LED1_Pin;
            break;

        case MODE_16_LEFT_MOTOR:
            // 模式1：LED2 常亮
            interval = BLINK_ALWAYS_ON;
            target_port = GPIOA;
            target_pin = LED2_Pin;
            break;
				
				case MODE_16_RIGHT_MOTOR:
            // 模式2：LED2 慢闪 (500ms)
            interval = BLINK_NORMAL_MS;
            target_port = GPIOA;
            target_pin = LED2_Pin;
            break;

        case MODE_STANDBY:
            // 模式1：LED3 常亮 -> 表示休眠/待机
            interval = BLINK_ALWAYS_ON;
            target_port = LED3_GPIO_Port;
            target_pin = LED3_Pin;
            break;
    }

    // 2. 执行动作
    if (interval == BLINK_ALWAYS_ON)
    {
        //如果是常亮模式，强制点亮 (双重保险，防止被误关)
        HAL_GPIO_WritePin(target_port, target_pin, LED_ON);
    }
    else
    {
        // 闪烁逻辑
        uint32_t now = HAL_GetTick();
        if (now - led_tick >= interval)
        {
            led_tick = now; // 更新时间戳
            HAL_GPIO_TogglePin(target_port, target_pin); // 翻转
        }
    }
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
	// 1. 修正：先关闭总中断，确保初始化期间不受 Bootloader 残留中断干扰
    __disable_irq();
	// 1. 中断向量表重定向 (偏移量必须是 0x200 的倍数)
    SCB->VTOR = 0x08003000; 
  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */
	
  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_CAN_Init();
  MX_IWDG_Init();
  /* USER CODE BEGIN 2 */
	// 2. 重新开启在 Bootloader 中关闭的总中断
	__enable_irq();
	User_Init_Config();//初始化参数  
	uint32_t tick = 0;
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
		HAL_IWDG_Refresh(&hiwdg);
		// 1. 处理 LED 闪烁
		Task_LED_Process();
		// 2. 处理 CAN 接收命令 (最高优先级，随时处理)
    Task_CAN_Process();
		key_switch_mode();
    // 3. 周期性任务 (1ms tick)
    if(tick != HAL_GetTick())
    {
        tick = HAL_GetTick();

        // 4. 错误检测与恢复
        // 如果系统处于故障态，Task_Error_Recovery 返回 1，不执行运动控制
        if (Task_Error_Recovery() == 0) 
        {
            // 5. 系统正常，根据模式选择控制逻辑
            if (current_sys_mode == MODE_16_LEFT_MOTOR || current_sys_mode == MODE_16_RIGHT_MOTOR)
            {
                // Key2 触发的旧版/特定通信方式
                Task_Legacy_Protocol_Control();
            }
            else
            {
                // 其他模式（MODE_6_NORMAL 等）使用原有的插补运动控制
                Task_Motion_Control();
            }
        }
    }
  }
		
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_LSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.LSIState = RCC_LSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI_DIV2;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while(1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
