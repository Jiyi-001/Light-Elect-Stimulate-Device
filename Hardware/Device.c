#include "stm32f10x.h"                  // Device header
#include "Serial.h"
#include "Device.h"
#include "Timer.h"
#include "Power_probe.h"
#include "DAC53401.h"
#include "DAC53401_Reg.h"
#include "TPL0501.h"
#include "Store.h"
#include "MyFLASH.h"
#include "Delay.h"

uint8_t OverFlow=0;
uint8_t state_flag=1;
uint8_t  Elect_error=0;
uint8_t  Light_error=0;
uint8_t  TIM3_flag = 0;
uint8_t  TIM5_flag = 0;
uint16_t total_Count=0;
uint16_t Count_1s=0;
uint16_t  AD0 = 0;
uint16_t  AD1 = 0;
uint16_t  AD2 = 0;
uint16_t  AD3 = 0;

extern uint8_t Channel_select;
extern uint8_t Light_WaveLength;
extern uint8_t Frequency_Light; 
extern uint8_t Power_Light;
extern uint8_t Amp_Electic_int;
extern uint16_t Amp_Electic_float;
extern uint8_t Frequency_Electic;
extern uint8_t Time_out;
extern uint8_t Flash_order;
void Send_ID(void)
{
    // 读取STM32F103的唯一ID
    uint32_t uniqueID[3];
    uniqueID[0] = *(uint32_t*)(0x1FFFF7E8);  // 低32位
    uniqueID[1] = *(uint32_t*)(0x1FFFF7EC);  // 中32位
    uniqueID[2] = *(uint32_t*)(0x1FFFF7F0);  // 高32位
    
    // 发送固定前缀
    Serial_SendByte(0xAB);
    Serial_SendByte(0xCD);
    Serial_SendByte(0xEF);
    Serial_SendByte(0x01);
    
    // 发送唯一ID（12字节）
    Serial_SendArray((uint8_t*)uniqueID, 12);
    
    // 发送固定后缀
    Serial_SendByte(0xDC);
    Serial_SendByte(0xBA);
}

void Device_state(void)
{
	Serial_SendByte(0xAB);
	Serial_SendByte(0xCD);
	Serial_SendByte(0xEF);
	Serial_SendByte(0x02);
    if(state_flag == 1)
    {
	Serial_SendByte(0x00);
	Serial_SendByte(0x01);
	}
	else if(state_flag == 2)
    {
	Serial_SendByte(0x00);
	Serial_SendByte(0x02);
    }
	else if(state_flag == 3)
    {
	Serial_SendByte(0x00);
	Serial_SendByte(0x03);
    }
	Serial_SendByte(0xDC);
	Serial_SendByte(0xBA);
}

void Send_Battery(void)
{
    Serial_SendByte(0xAB);
	Serial_SendByte(0xCD);
	Serial_SendByte(0xEF);
	Serial_SendByte(0x03);
	Serial_SendByte(0x00);
	Serial_SendByte(Power_Num());
	Serial_SendByte(0xDC);
	Serial_SendByte(0xBA);
}

void Data_check(void)
{
    Serial_SendByte(0xAB);
	Serial_SendByte(0xCD);
	Serial_SendByte(0xEF);
	Serial_SendByte(0x04);
    if (MyFLASH_ReadHalfWord(STORE_START_ADDRESS) != 0xA5A5)	
	{
		Serial_SendByte(0x00);
        Serial_SendByte(0xFF);
	}
	else 
	{
		Serial_SendByte(0x00);
        Serial_SendByte(0xAA);
	}
	Serial_SendByte(0xDC);
	Serial_SendByte(0xBA);
}

void Mode_Set(void)
{
	DAC53401_Init();
	TPL0501_Init();
	//光刺激输出
    if(Frequency_Light == 1)
	{
		if(Channel_select == 1)
		{
            Light1_Level(Power_Light,Light_WaveLength);
		}
		else if(Channel_select == 2)
		{
            Light2_Level(Power_Light,Light_WaveLength);
		}
	}
    else if(Frequency_Light > 1)
	{
		uint16_t Fre_buffer = 8000/Frequency_Light;
		TIM_Cmd(TIM5,DISABLE);
		TIM_PrescalerConfig(TIM5,Fre_buffer,TIM_PSCReloadMode_Immediate);
		TIM_GenerateEvent(TIM5, TIM_EventSource_Update);
		TIM_ClearFlag(TIM5,TIM_FLAG_Update);
        TIM_Cmd(TIM5,ENABLE);
	}
	Serial_SendString("\nLight ready!");
    //电刺激输出
    if(Frequency_Electic == 1)
	{
		if(Channel_select == 1)
		{
            Write_Channel1_CurrentValue(Amp_Electic_int,Amp_Electic_float);
		}
		else if(Channel_select == 2)
		{
            Write_Channel2_CurrentValue(Amp_Electic_int,Amp_Electic_float);
		}
	}
    else if(Frequency_Electic > 1)
	{
		uint16_t Fre_buffer = 8000/Frequency_Electic;
		TIM_Cmd(TIM3,DISABLE);
		TIM_PrescalerConfig(TIM3,Fre_buffer,TIM_PSCReloadMode_Immediate);
		TIM_GenerateEvent(TIM3, TIM_EventSource_Update);
		TIM_ClearFlag(TIM3,TIM_FLAG_Update);
    	TIM_Cmd(TIM3,ENABLE);

	}
	Serial_SendString("\nElect ready!");
	if(Time_out != 0)
	{
		total_Count = Time_out * 60;
        TIM_Cmd(TIM4,DISABLE);
		TIM_ClearFlag(TIM4,TIM_FLAG_Update);
		TIM_Cmd(TIM4,ENABLE);
	}
    Serial_SendByte(0xAB);
	Serial_SendByte(0xCD);
	Serial_SendByte(0xEF);
	Serial_SendByte(0x05);
	Serial_SendByte(0x00);
	Serial_SendByte(0x01);
    Serial_SendByte(0xDC);
	Serial_SendByte(0xBA);
	state_flag = 3;
//刺激开始的标志，可以在这里写

	// 发送治疗开始时间
	Send_Treatment_Start_Time();

//开启开路检测
	TIM_Cmd(TIM2,ENABLE);
}

uint8_t OverFlow_Flag(void)
{
    if(OverFlow == 1)
	{
		OverFlow = 0;
		return 1;
	}
    return 0;
}

void Data_Clear(void)
{
    // 1. 执行数据清除
    Store_Clear();
    Flash_order = 1;
    
    // 2. 验证清除是否成功
    uint8_t clear_result = Data_Clear_Validation_Check();
    
    // 3. 发送清除结果响应
    Send_Data_Clear_Response(clear_result);
}

void TIM3_IRQHandler(void)
{
	if (TIM_GetITStatus(TIM3, TIM_IT_Update) == SET)
	{
		static volatile uint16_t count_Elect;
		count_Elect++;
		// Serial_SendByte(count_Elect>>8);  // 注释掉调试输出
		// Serial_SendByte(count_Elect);
		static volatile uint8_t ElectWave_flag = 0;
		TIM_ClearITPendingBit(TIM3, TIM_IT_Update);
		if(ElectWave_flag == 0)
			{
                if(Channel_select == 1)
			    {
                    Write_Channel1_CurrentValue(Amp_Electic_int,Amp_Electic_float);
			    }
			    if(Channel_select == 2)
			    {
                    Write_Channel2_CurrentValue(Amp_Electic_int,Amp_Electic_float);
			    }
				ElectWave_flag = 1;
			}
			else if(ElectWave_flag == 1)
			{
                if(Channel_select == 1)
			    {
                    Write_Channel1_CurrentValue(0x00,0x012C);
			    }
			    if(Channel_select == 2)
			    {
                    Write_Channel2_CurrentValue(0x00,0x012C);
			    }
				ElectWave_flag = 0;
			}
	}
}


//AA11FF01032A0001005001000000020111FF
void TIM5_IRQHandler(void)
{
//Fre软计数
	static volatile uint16_t count_light;
	if (TIM_GetITStatus(TIM5, TIM_IT_Update) == SET)
	{
		static volatile uint8_t LightWave_flag = 0;
		count_light++;
		// Serial_SendByte(count_light>>8);  // 注释掉调试输出
		// Serial_SendByte(count_light);
		TIM_ClearITPendingBit(TIM5, TIM_IT_Update);
		if(LightWave_flag == 0)
		{
            if(Channel_select == 1)
		    {
                Light1_Level(Power_Light,Light_WaveLength);
		    }
		    if(Channel_select == 2)
		    {
                Light2_Level(Power_Light,Light_WaveLength);
		    }
			LightWave_flag = 1;
		}
		else if(LightWave_flag == 1)
		{
            if(Channel_select == 1)
		    {
                Light1_Level(0,Light_WaveLength);
		    }
		    if(Channel_select == 2)
		    {
                Light2_Level(0,Light_WaveLength);
		    }
			LightWave_flag = 0;
		}
		if(OverFlow == 1)
		{
			TIM_Cmd(TIM2,DISABLE);
			TIM_Cmd(TIM3,DISABLE);
			Write_Channel1_CurrentValue(0x00,0x012C);
			Write_Channel2_CurrentValue(0x00,0x012C);
       		DAC53401_WriteReg_Channel1(DAC_DATA,0x00,0x00);
			DAC53401_WriteReg_Channel2(DAC_DATA,0x00,0x00);
       	    TIM_Cmd(TIM4,DISABLE);
			Count_1s = 0; 
			Channel_select = 0;
			Serial_SendString("Treatment has ended\n");
    	    Serial_SendString("Waiting for command...\n");
			state_flag = 1;
			//结束标志位，结束的时间可以在这里读
			TIM5_DISABLE();
			OverFlow = 0;
			SysTick->CTRL = SysTick_CTRL_ENABLE_Msk | SysTick_CTRL_CLKSOURCE_Msk;
	}
	}
}

void TIM4_IRQHandler(void)
{
		if (TIM_GetITStatus(TIM4, TIM_IT_Update) == SET)
		{
			TIM_ClearITPendingBit(TIM4, TIM_IT_Update);
			Count_1s++;
			if(Count_1s == total_Count)
			{
				OverFlow = 1;
			}
		}
}

void TIM2_IRQHandler(void)
{
	if (TIM_GetITStatus(TIM2, TIM_IT_Update) == SET)
	{
	    TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
		AD0 = MalfunctionCheck_GetValue(ADC_Channel_10);
		AD1 = MalfunctionCheck_GetValue(ADC_Channel_11);
		AD2 = MalfunctionCheck_GetValue(ADC_Channel_12);
		AD3 = MalfunctionCheck_GetValue(ADC_Channel_13);
		if(Channel_select == 1)
		{
            if(AD0<10)
			{
                Elect_error = 1;
			}
			else  Elect_error = 0;
            if(AD2<10)
			{
                Light_error = 1;
			}
			else  Light_error = 0;
		}
		else if(Channel_select == 2)
		{
            if(AD1<10)
			{
                Elect_error = 2;
			}
			else  Elect_error = 0;
            if(AD3<10)
			{
                Light_error = 2;
			}
			else  Elect_error = 0;
		}
		if((Elect_error != 0)||(Light_error != 0))
	{
        if(Elect_error == 1)
		{
            Serial_SendString("Elect 1 error\n");
		}
		if(Elect_error == 2)
		{
			Serial_SendString("Elect 2 error\n");
		}
		if(Light_error == 1)
		{
			Serial_SendString("Light 1 error\n");
		}
		if(Light_error == 2)
		{
			Serial_SendString("Light 2 error\n");
		}
	}
	}
}
