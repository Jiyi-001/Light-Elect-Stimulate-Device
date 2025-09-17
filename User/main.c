#include "stm32f10x.h"                  // Device header
#include "OLED.h"
#include "TPL0501.h"
#include "DAC53401.h"
#include "Delay.h"
#include "Store.h"
//串口版无需按键   但占用按键的定时器
#include "Key.h"
#include "Power_probe.h"
#include "Serial.h"
#include "Device.h"
#include "RTC.h"
#include "DAC53401_Reg.h"
#include "Timer.h"

uint16_t Rx_buffer;
uint8_t rxlength_s = 0;
uint8_t Flash_order = 1;
uint16_t Rx_buffer = 0;
uint8_t Rx_Array_2byte[2];
uint8_t Rx_Array_6byte[6];
uint8_t Rx_Array_10byte[10];
uint8_t Rx_Array_14byte[14];
extern 	float Current;
extern  uint16_t total_Count;
extern  uint16_t Count_1s;
extern  uint8_t  Light_LevelData;
extern	uint8_t  Mode_Flag;
extern  uint8_t  Wave_Level;
extern  uint8_t  Wave_Frequency;
extern  uint8_t  state_flag;
extern  uint16_t  Timer_1s;
//Mode_Set Parameter Configue
extern  uint8_t  Channel_select;
//MalfunctionCheck Flag Configue
extern  uint8_t  Elect_error;
extern  uint8_t  Light_error;
extern  uint8_t  OverFlow;

int main(void)
{
    OLED_Init();
	Serial_Init();
	Powerprobe_Init();
	MalfunctionCheck_Init();
	Store_Init();
	RTC_Init();  // 初始化RTC
	DAC53401_Init();
	TPL0501_Init();
	GPIO_ResetBits(GPIOC,GPIO_Pin_11);
	Delay_s(1);
	GPIO_SetBits(GPIOC,GPIO_Pin_11);
	Delay_ms(1);
	TIM2_Init();
	TIM4_Init();
    TIM3_Init();
    TIM5_Init();
	Key_Init();  // 初始化PB15按键
	DAC53401_WriteReg_Channel1(0xD1,0x01,0xE0);
	DAC53401_WriteReg_Channel2(0xD1,0x01,0xE0);
	for(uint8_t i=0;i<128;i++)
	{
        if(Store_Data[i*8] == 0xA5A5)
		{
            Flash_order++;
		}
	}
	
	// 显示启动信息和当前时间
	Serial_SendString("System started successfully!\n");
	char timeStr[30];
	RTC_GetDateString(timeStr);
	Serial_SendString("Current time: ");
	Serial_SendString(timeStr);
	Serial_SendString("\n");
	
    while(1)
{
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
			
			// 发送治疗结束时间
			Send_Treatment_End_Time();
			
			Serial_SendString("Treatment has ended\n");
    	    Serial_SendString("Waiting for command...\n");
			state_flag = 1;
			TIM5_DISABLE();
			OverFlow = 0;
			SysTick->CTRL = SysTick_CTRL_ENABLE_Msk | SysTick_CTRL_CLKSOURCE_Msk;
	}
	Rx_errortip(Serial_GetRxErrorFlag());
	if(Serial_GetRxFlag() == 1)
	{
	    Uart_cmd();
	}
}
}


