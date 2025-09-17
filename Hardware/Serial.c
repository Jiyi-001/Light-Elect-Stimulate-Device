#include "stm32f10x.h"                  // Device header
#include <stdio.h>
#include <stdarg.h>
#include "Store.h"
#include "MyFLASH.h"
#include "Delay.h"
#include "Serial.h"
#include "Device.h"
#include "RTC.h"

uint8_t Serial_RxData;
uint8_t Serial_RxFlag;
uint8_t Error_flag;
uint8_t Channel_select=1;
uint8_t Light_WaveLength;
uint8_t Frequency_Light = 1; 
uint8_t Power_Light = 0;
uint8_t Amp_Electic_int = 0;
uint16_t Amp_Electic_float = 0;
uint8_t Frequency_Electic = 1;
uint8_t Time_out = 5;
extern uint8_t Flash_order;
uint8_t Patient_info[16];

extern uint8_t state_flag;
extern uint8_t rxlength_s;
extern uint16_t Rx_buffer;
extern uint8_t Rx_Array_2byte[2];
extern uint8_t Rx_Array_6byte[6];
extern uint8_t Rx_Array_10byte[10];
extern uint8_t Rx_Array_14byte[14];

// RTC时间设置相关变量
uint8_t RTC_TimeData[12];  // 存储时间数据 YYMMDDHHMMSS (12个字符)
uint8_t RTC_TimeDataIndex = 0;
uint8_t RTC_ErrorCount = 0;  // 错误计数器

void Serial_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	USART_InitTypeDef USART_InitStructure;
	USART_InitStructure.USART_BaudRate = 115200;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_Init(USART1, &USART_InitStructure);
	
	USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
	
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);
	
	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_Init(&NVIC_InitStructure);
	
	USART_Cmd(USART1, ENABLE);
}

void Serial_SendByte(uint8_t Byte)
{
	USART_SendData(USART1, Byte);
	while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
}

void Serial_SendArray(uint8_t *Array, uint16_t Length)
{
	uint16_t i;
	for (i = 0; i < Length; i ++)
	{
		Serial_SendByte(Array[i]);
	}
}

void Serial_SendString(char *String)
{
	uint8_t i;
	for (i = 0; String[i] != '\0'; i ++)
	{
		Serial_SendByte(String[i]);
	}
}

uint32_t Serial_Pow(uint32_t X, uint32_t Y)
{
	uint32_t Result = 1;
	while (Y --)
	{
		Result *= X;
	}
	return Result;
}

void Serial_SendNumber(uint32_t Number, uint8_t Length)
{
	uint8_t i;
	for (i = 0; i < Length; i ++)
	{
		Serial_SendByte(Number / Serial_Pow(10, Length - i - 1) % 10 + '0');
	}
}

uint8_t Serial_GetRxFlag(void)
{
	if (Serial_RxFlag == 1)
	{
		Serial_RxFlag = 0;
		return 1;
	}
	return 0;
}

uint8_t Serial_GetRxErrorFlag(void)
{
	if (Error_flag == 1)
	{
		Error_flag = 0;
		return 1;
	}
	else if (Error_flag == 2)
	{
		Error_flag = 0;
		return 2;
	}
	return 0;
}

void USART1_IRQHandler(void)
{
	static uint8_t Rx_state = 0;    
	static uint8_t rxlength=0;   
	static uint8_t prxbuffer=0;
	if (USART_GetITStatus(USART1, USART_IT_RXNE) == SET)
	{
        uint8_t Rx_data = USART_ReceiveData(USART1);
        
        // RTC时间设置模式下的数据处理
        if (RTC_TimeSettingFlag)
        {
            if (Rx_data >= '0' && Rx_data <= '9')
            {
                RTC_TimeData[RTC_TimeDataIndex] = Rx_data - '0';
                RTC_TimeDataIndex++;
                
                if (RTC_TimeDataIndex >= 12)
                {
                    // 接收完12位时间数据，解析并设置时间
                    RTC_TimeTypeDef newTime;
                    newTime.year = RTC_TimeData[0] * 10 + RTC_TimeData[1];
                    newTime.month = RTC_TimeData[2] * 10 + RTC_TimeData[3];
                    newTime.day = RTC_TimeData[4] * 10 + RTC_TimeData[5];
                    newTime.hour = RTC_TimeData[6] * 10 + RTC_TimeData[7];
                    newTime.minute = RTC_TimeData[8] * 10 + RTC_TimeData[9];
                    newTime.second = RTC_TimeData[10] * 10 + RTC_TimeData[11];
                    
                    if (RTC_SetTime(&newTime) == RTC_OK)
                    {
                        Serial_SendString("RTC time set successfully!\n");
                        char timeStr[30];
                        RTC_GetDateString(timeStr);
                        Serial_SendString("Current time: ");
                        Serial_SendString(timeStr);
                        Serial_SendString("\n");
                    }
                    else
                    {
                        Serial_SendString("RTC time set failed! Invalid time data.\n");
                    }
                    
                    RTC_TimeSettingFlag = 0;
                    RTC_TimeDataIndex = 0;
                    RTC_ErrorCount = 0;
                }
            }
            else if (Rx_data == '\n' || Rx_data == '\r')
            {
                // 回车键确认输入
                if (RTC_TimeDataIndex > 0 && RTC_TimeDataIndex < 12)
                {
                    // 输入位数不够，提示错误
                    RTC_TimeDataIndex = 0;
                    RTC_ErrorCount++;
                    
                    if (RTC_ErrorCount >= 3)
                    {
                        RTC_TimeSettingFlag = 0;
                        RTC_ErrorCount = 0;
                        Serial_SendString("Too many errors! RTC time setting mode exited.\n");
                    }
                    else
                    {
                        Serial_SendString("Incomplete input! Need exactly 12 digits.\n");
                        Serial_SendString("Format: YYMMDDHHMMSS (e.g., 241201143000 for 2024/12/01 14:30:00)\n");
                        Serial_SendString("Please try again: ");
                    }
                }
                // 如果输入位数正确(12位)，会在上面的数字处理中自动处理
            }
            else if (Rx_data == ' ' || Rx_data == '\t')
            {
                // 忽略空格和制表符
            }
            else if (Rx_data == 'q' || Rx_data == 'Q')
            {
                // 退出时间设置模式
                RTC_TimeSettingFlag = 0;
                RTC_TimeDataIndex = 0;
                RTC_ErrorCount = 0;
                Serial_SendString("RTC time setting mode exited.\n");
            }
            else
            {
                // 无效字符，重置并提示重新输入
                RTC_TimeDataIndex = 0;
                RTC_ErrorCount++;
                
                if (RTC_ErrorCount >= 3)
                {
                    // 错误次数过多，自动退出
                    RTC_TimeSettingFlag = 0;
                    RTC_ErrorCount = 0;
                    Serial_SendString("Too many errors! RTC time setting mode exited.\n");
                }
                else
                {
                    Serial_SendString("Invalid character! Please send only digits (0-9) or 'q' to quit.\n");
                    Serial_SendString("Format: YYMMDDHHMMSS (e.g., 241201143000 for 2024/12/01 14:30:00)\n");
                    Serial_SendString("Please try again: ");
                }
            }
            
            USART_ClearITPendingBit(USART1, USART_IT_RXNE);
            return;
        }
	    if(Rx_state == 0)
	    {
			if(Rx_data == 0xAA)
			{	
		        Rx_state = 1;
			}
			else
			{
				Error_flag = 1;
			}
		}
		else if(Rx_state == 1)
	    {
			if(Rx_data == 0x00)
			{	
		        Rx_state = 2;
				rxlength = 2;
			}
			else if(Rx_data == 0x11)
			{
				Rx_state = 2;
				rxlength = 14;
			}
			else if(Rx_data == 0x22)
			{
				Rx_state = 2;
				rxlength = 10;
			}
			else
			{
				Rx_state = 0; 
				Error_flag = 1;
			}
		}
        else if(Rx_state == 2)
		{
			if(rxlength==2)
			{
		        Rx_Array_2byte[prxbuffer]=Rx_data;
				prxbuffer++;
				if(prxbuffer == rxlength)
				{
					Rx_state = 3;
				}
			}
			else if(rxlength==10)
			{
		        Rx_Array_10byte[prxbuffer]=Rx_data;
				prxbuffer++;
				if(prxbuffer == rxlength)
				{
					Rx_state = 3;
				}
			}
			else if(rxlength==14)
			{
                Rx_Array_14byte[prxbuffer]=Rx_data;
				prxbuffer++;
				if(prxbuffer == rxlength)
				{
					Rx_state = 3;
				}
			}
		}
        else if(Rx_state == 3)
		{
			prxbuffer = 0;
		    if(((rxlength == 2) && (Rx_data == 0x00))||((rxlength == 10) && (Rx_data == 0x22))||((rxlength == 14) && (Rx_data == 0x11)))
			{
		        Rx_state = 4;
			}
		    else
			{
				Rx_state = 0;
				Error_flag = 1;
			}
		}
		else if(Rx_state == 4)
		{
		    if(Rx_data == 0xFF){
		        Rx_state = 0;
				Serial_RxFlag = 1;
				rxlength_s = rxlength;
			}
		    else
			{
				Rx_state = 0;
				Error_flag = 1;
			}
		}
		USART_ClearITPendingBit(USART1, USART_IT_RXNE);
	}
}

void Rx_errortip(uint8_t errorflag)
{
    if(errorflag == 1)
	{
    Serial_SendString("The command check bit error\n"); 
    Serial_SendString("Re-enter command please...\n");
	}
	else if(errorflag == 2)
	{
    Serial_SendString("The command check bit error\n");
    Serial_SendString("Re-enter command please...\n");
	}
    Delay_ms(20);
}

void Uart_cmd(void)
{
	if(rxlength_s == 2)
	{
	    Rx_buffer = (Rx_Array_2byte[0] <<8) | Rx_Array_2byte[1]; 
	    switch(Rx_buffer)
	    {
	    	case 0xC001:  Send_ID();       break;
	    	case 0xC002:  Device_state();  break;
	    	case 0xC003:  Send_Battery();  break;
	    	case 0xC004:  Data_check();    break;
	    	case 0xC005:  Mode_Set();      break;
	    	case 0xC006:  RTC_TimeSettingMode(); break;
	    	case 0xC007:  RTC_GetCurrentTime(); break;
	    	case 0xC008:  RTC_TestTimer(); break;
	    	case 0xC009:  Query_All_Patient_Info(); break;
	    	case 0xC00A:  Data_Clear();    break;
	    	default: break;
	    }
		Rx_buffer = 0X0000;
	}

	else if(rxlength_s == 10)
	{
		// 1. 构建患者信息结构
		Patient_info[0] = 0xA5;
		Patient_info[1] = 0xA5;
		Patient_info[2] = 0x00;
		Patient_info[3] = Flash_order;
		Patient_info[4] = 0xF0;
		Patient_info[5] = 0xF0;
        for(uint8_t i=0;i<10;i++)
		{
			Patient_info[6+i] = Rx_Array_10byte[i];
		}
		
		// 2. 数据转换和存储
		for(uint8_t i=0;i<8;i++)
		{
		    Store_Data[(Flash_order - 1)*8 + i] = ((Patient_info[i*2] << 8) | Patient_info[i*2 + 1]);
		}
		Store_Save();
		
		// 3. 综合验证患者数据设置是否成功
		uint8_t patient_result = Patient_Data_Validation_Check();
		
		// 4. 发送患者数据设置结果响应
		Send_Patient_Data_Response(patient_result);
		
		// 5. 如果设置成功，递增患者序号
		if(patient_result == 0xAA) {
			Flash_order++;
		}
	}
	else if(rxlength_s == 14)
	{
		TIM_Cmd(TIM3,DISABLE);
		TIM_Cmd(TIM5,DISABLE);
        if(Rx_Array_14byte[0]==0xFF)
		{
            // 解析14字节配置参数
            if(Rx_Array_14byte[1]==0x01){
                Channel_select = 1;
			}
			else if(Rx_Array_14byte[1]==0x02){
                Channel_select = 2;
			}
			else {
                Channel_select = Rx_Array_14byte[1];  // 设置无效通道值用于检测
			}
			Rx_buffer = (Rx_Array_14byte[2]<<8)|Rx_Array_14byte[3];
            if(Rx_buffer == 0x032A){
                Light_WaveLength = 1;
			}
            else if(Rx_buffer == 0x0428){
                Light_WaveLength = 2;
			}
			else {
                Light_WaveLength = 0;  // 设置无效波长值用于检测
			}
            Frequency_Light = Rx_Array_14byte[5];
			Power_Light = Rx_Array_14byte[7];
			Amp_Electic_int = Rx_Array_14byte[8];
            Amp_Electic_float = (Rx_Array_14byte[9]<<8)|Rx_Array_14byte[10];
			Frequency_Electic = Rx_Array_14byte[12];
			Time_out = Rx_Array_14byte[13];
			
			// 验证配置参数有效性
			uint8_t config_result = Config_Validation_Check();
			
			// 发送配置结果响应
			Send_Config_Response(config_result);
			
			// 如果配置成功，设置状态标志
			if(config_result == 0xAA) {
				state_flag = 2;
			}
		}
	}
		
}

void RTC_GetCurrentTime(void)
{
    char timeStr[30];
    RTC_GetDateString(timeStr);
    Serial_SendString("Current time: ");
    Serial_SendString(timeStr);
    Serial_SendString("\n");
}

void RTC_ResetErrorCount(void)
{
    RTC_ErrorCount = 0;
}

/**
 * @brief  验证14字节配置参数的有效性
 * @param  None
 * @retval 0xAA: 配置成功, 0xFF: 配置失败
 */
uint8_t Config_Validation_Check(void)
{
    // 1. 通道选择检测
    if (Channel_select != 1 && Channel_select != 2) {
        return 0xFF;  // 通道无效
    }
    
    // 2. 光波长检测
    if (Light_WaveLength != 1 && Light_WaveLength != 2) {
        return 0xFF;  // 波长无效
    }
    
    // 3. 光频率检测 (1-50 Hz)
    if (Frequency_Light < 1 || Frequency_Light > 50) {
        return 0xFF;  // 光频率无效
    }
    
    // 4. 电频率检测 (1-50 Hz)
    if (Frequency_Electic < 1 || Frequency_Electic > 50) {
        return 0xFF;  // 电频率无效
    }
    
    // 5. 光功率检测 (0-200)
    if (Power_Light < 0 || Power_Light > 200) {
        return 0xFF;  // 光功率超出范围
    }
    
    // 6. 电流强度检测 (0-8mA)
    uint16_t total_current_uA = Amp_Electic_int * 1000 + Amp_Electic_float;
    if (total_current_uA > 8000) {  // 8mA = 8000μA
        return 0xFF;  // 电流强度过大
    }
    
    // 7. 治疗时长检测 (1-60分钟)
    if (Time_out < 1 || Time_out > 60) {
        return 0xFF;  // 治疗时长无效
    }
    
    return 0xAA;  // 配置成功
}

/**
 * @brief  发送配置结果响应
 * @param  result: 配置结果 (0xAA: 成功, 0xFF: 失败)
 * @retval None
 */
void Send_Config_Response(uint8_t result)
{
    Serial_SendByte(0xAB);
    Serial_SendByte(0xCD);
    Serial_SendByte(0xEF);
    Serial_SendByte(0x05);
    Serial_SendByte(0x00);
    Serial_SendByte(result);
    Serial_SendByte(0xDC);
    Serial_SendByte(0xBA);
}

/**
 * @brief  综合验证患者数据设置是否成功
 * @param  None
 * @retval 0xAA: 设置成功, 0xFF: 设置失败
 */
uint8_t Patient_Data_Validation_Check(void)
{
    // 1. 容量检查
    if(Flash_order > 128) {
        return 0xFF;  // 超出最大患者数量
    }
    
    // 2. 标识符检查
    uint16_t identifier = MyFLASH_ReadHalfWord(STORE_START_ADDRESS + 16*(Flash_order-1));
    if(identifier != 0xA5A5) {
        return 0xFF;  // 数据标识符错误
    }
    
    // 3. 序号检查
    uint16_t read_back = MyFLASH_ReadHalfWord(STORE_START_ADDRESS + 16*(Flash_order-1) + 2);
    if((uint8_t)read_back != Flash_order) {
        return 0xFF;  // 序号错误
    }
    
    // 4. 数据完整性检查
    // 检查患者数据是否全为0（可能表示写入失败）
    uint8_t all_zero = 1;
    for(uint8_t i = 0; i < 5; i++) {
        uint16_t data = MyFLASH_ReadHalfWord(STORE_START_ADDRESS + 16*(Flash_order-1) + 6 + i*2);
        if(data != 0x0000) {
            all_zero = 0;
            break;
        }
    }
    if(all_zero) {
        return 0xFF;  // 数据全为0，可能写入失败
    }
    
    return 0xAA;  // 所有检查通过
}

/**
 * @brief  发送患者数据设置结果响应
 * @param  result: 设置结果 (0xAA: 成功, 0xFF: 失败)
 * @retval None
 */
void Send_Patient_Data_Response(uint8_t result)
{
    Serial_SendByte(0xAB);
    Serial_SendByte(0xCD);
    Serial_SendByte(0xEF);
    Serial_SendByte(0x10);
    Serial_SendByte(0x00);
    Serial_SendByte(result);
    Serial_SendByte(0xDC);
    Serial_SendByte(0xBA);
}

/**
 * @brief  验证数据清除是否成功
 * @param  None
 * @retval 0xAA: 清除成功, 0xFF: 清除失败
 */
uint8_t Data_Clear_Validation_Check(void)
{
    // 1. 检查Flash页是否被正确擦除（检查前几个关键位置）
    for(uint8_t i = 0; i < 10; i++) {  // 检查前10个16位数据
        uint16_t data = MyFLASH_ReadHalfWord(STORE_START_ADDRESS + i * 2);
        if(data != 0x0000) {
            return 0xFF;  // 数据未清零
        }
    }
    
    // 2. 检查SRAM数组是否被清零
    for(uint16_t i = 0; i < STORE_COUNT; i++) {
        if(Store_Data[i] != 0x0000) {
            return 0xFF;  // SRAM数据未清零
        }
    }
    
    // 3. 检查Flash_order是否被重置为1
    if(Flash_order != 1) {
        return 0xFF;  // 患者序号未重置
    }
    
    return 0xAA;  // 所有检查通过
}

/**
 * @brief  发送数据清除结果响应
 * @param  result: 清除结果 (0xAA: 成功, 0xFF: 失败)
 * @retval None
 */
void Send_Data_Clear_Response(uint8_t result)
{
    Serial_SendByte(0xAB);
    Serial_SendByte(0xCD);
    Serial_SendByte(0xEF);
    Serial_SendByte(0x10);
    Serial_SendByte(0x00);
    Serial_SendByte(result);
    Serial_SendByte(0xDC);
    Serial_SendByte(0xBA);
}

/**
 * @brief  查询所有患者信息
 * @param  None
 * @retval None
 */
void Query_All_Patient_Info(void)
{
    uint8_t patient_count = 0;
    
    // 1. 统计有效患者数量
    for(uint8_t i = 0; i < 128; i++) {
        if(Store_Data[i*8] == 0xA5A5) {
            patient_count++;
        }
    }
    
    // 2. 发送患者数量信息
    Serial_SendByte(0xAB);
    Serial_SendByte(0xCD);
    Serial_SendByte(0xEF);
    Serial_SendByte(0x09);
    Serial_SendByte(0x00);
    Serial_SendByte(patient_count);
    Serial_SendByte(0xDC);
    Serial_SendByte(0xBA);
    
    // 3. 发送每个患者的详细信息
    for(uint8_t i = 0; i < 128; i++) {
        if(Store_Data[i*8] == 0xA5A5) {
            // 发送单个患者信息
            Send_Single_Patient_Info(i);
        }
    }
}

/**
 * @brief  发送单个患者信息
 * @param  patient_index: 患者索引 (0-127)
 * @retval None
 */
void Send_Single_Patient_Info(uint8_t patient_index)
{
    // 发送患者信息头部
    Serial_SendByte(0xAB);
    Serial_SendByte(0xCD);
    Serial_SendByte(0xEF);
    Serial_SendByte(0x09);
    Serial_SendByte(0x01);  // 0x01表示单个患者信息
    
    // 发送患者序号
    uint8_t patient_order = (uint8_t)Store_Data[patient_index*8 + 1];
    Serial_SendByte(patient_order);
    
    // 发送患者数据（10字节）
    for(uint8_t i = 0; i < 5; i++) {
        uint16_t data = Store_Data[patient_index*8 + 3 + i];
        Serial_SendByte(data >> 8);    // 高字节
        Serial_SendByte(data & 0xFF);  // 低字节
    }
    
    // 发送结束标志
    Serial_SendByte(0xDC);
    Serial_SendByte(0xBA);
}

/**
 * @brief  发送治疗开始时间
 * @param  None
 * @retval None
 */
void Send_Treatment_Start_Time(void)
{
    char timeStr[30];
    
    // 初始化缓冲区
    for(uint8_t i = 0; i < 30; i++) {
        timeStr[i] = 0;
    }
    
    RTC_GetDateString(timeStr);
    
    // 发送治疗开始时间信息
    Serial_SendByte(0xAB);
    Serial_SendByte(0xCD);
    Serial_SendByte(0xEF);
    Serial_SendByte(0x11);  // 0x11表示治疗开始时间
    Serial_SendByte(0x00);
    
    // 发送时间字符串（最多30字节）
    for(uint8_t i = 0; i < 30 && timeStr[i] != '\0'; i++) {
        Serial_SendByte(timeStr[i]);
    }
    
    // 发送结束标志
    Serial_SendByte(0xDC);
    Serial_SendByte(0xBA);
}

/**
 * @brief  发送治疗结束时间
 * @param  None
 * @retval None
 */
void Send_Treatment_End_Time(void)
{
    char timeStr[30];
    
    // 初始化缓冲区
    for(uint8_t i = 0; i < 30; i++) {
        timeStr[i] = 0;
    }
    
    RTC_GetDateString(timeStr);
    
    // 发送治疗结束时间信息
    Serial_SendByte(0xAB);
    Serial_SendByte(0xCD);
    Serial_SendByte(0xEF);
    Serial_SendByte(0x12);  // 0x12表示治疗结束时间
    Serial_SendByte(0x00);
    
    // 发送时间字符串（最多30字节）
    for(uint8_t i = 0; i < 30 && timeStr[i] != '\0'; i++) {
        Serial_SendByte(timeStr[i]);
    }
    
    // 发送结束标志
    Serial_SendByte(0xDC);
    Serial_SendByte(0xBA);
}

/**
 * @brief  发送设备ID（基于STM32F103唯一ID）
 * @param  None
 * @retval None
 */
