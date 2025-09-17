#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "Serial.h"
#include "Device.h"
#include "DAC53401.h"
#include "TPL0501.h"
#include "DAC53401_Reg.h"

// 外部变量声明
extern uint8_t state_flag;
extern uint8_t Channel_select;
extern uint8_t Light_WaveLength;
extern uint8_t Frequency_Light;
extern uint8_t Power_Light;
extern uint8_t Amp_Electic_int;
extern uint16_t Amp_Electic_float;
extern uint8_t Frequency_Electic;
extern uint8_t Time_out;
extern uint16_t Count_1s;
extern uint16_t total_Count;

// 按键初始化函数
void Key_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
    
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;  // 上拉输入
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_15;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    
    // 配置外部中断
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOB, GPIO_PinSource15);
    
    EXTI_InitTypeDef EXTI_InitStructure;
    EXTI_InitStructure.EXTI_Line = GPIO_Pin_15;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;  // 下降沿触发
    EXTI_Init(&EXTI_InitStructure);
    
    // 配置NVIC
    NVIC_InitTypeDef NVIC_InitStructure;
    NVIC_InitStructure.NVIC_IRQChannel = EXTI15_10_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_Init(&NVIC_InitStructure);
    
    Serial_SendString("PB15 Key initialized\n");
}

// 按键启动治疗函数
void Key_Start_Treatment(void)
{
    // 检查是否有有效的治疗参数
    if(Channel_select == 0 || Light_WaveLength == 0)
    {
        Serial_SendString("No valid treatment parameters! Please configure first.\n");
        return;
    }
    
    // 调用与C005指令相同的功能
    Mode_Set();
    
    Serial_SendString("Treatment started by key press\n");
}

// 按键停止治疗函数
void Key_Stop_Treatment(void)
{
    // 停止所有定时器
    TIM_Cmd(TIM2, DISABLE);
    TIM_Cmd(TIM3, DISABLE);
    TIM_Cmd(TIM4, DISABLE);
    TIM_Cmd(TIM5, DISABLE);
    
    // 停止刺激输出
    Write_Channel1_CurrentValue(0x00, 0x012C);
    Write_Channel2_CurrentValue(0x00, 0x012C);
    DAC53401_WriteReg_Channel1(DAC_DATA, 0x00, 0x00);
    DAC53401_WriteReg_Channel2(DAC_DATA, 0x00, 0x00);
    
    // 重置状态
    Count_1s = 0;
    Channel_select = 0;
    state_flag = 1;
    
    // 发送治疗结束时间
    Send_Treatment_End_Time();
    
    Serial_SendString("Treatment stopped by key press\n");
    Serial_SendString("Waiting for command...\n");
}

// PB15按键中断处理函数（需要在Power_probe.c中调用）
void Key_EXTI15_Handler(void)
{
    if(EXTI_GetITStatus(EXTI_Line15) == SET)
    {
        // 防抖延时
        Delay_ms(50);
        
        // 再次确认按键状态
        if(GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_15) == 0)
        {
            if(state_flag == 1)  // 待机状态
            {
                // 启动治疗
                Key_Start_Treatment();
            }
            else if(state_flag == 3)  // 治疗中状态
            {
                // 停止治疗
                Key_Stop_Treatment();
            }
        }
        
        EXTI_ClearITPendingBit(EXTI_Line15);
    }
}

//
//#define  Delay_time  200
//
//uint16_t TIMER = 0;
//float    Current = 0.0005;
//uint8_t  Light_LevelData = 0;
//uint8_t  Mode_Flag=0;
//uint8_t  Wave_Frequency=5;
////uint8_t  Current_Count = 3;
//uint8_t Key_Enter = 0;	//确认键
//uint8_t Key_Back = 0;	//返回键
//uint8_t Key_Up = 0;		//上
//uint8_t Key_Down = 0;	//下
//uint8_t fanhui_flag = 0;
//uint8_t Powerdown_time = 10;
//uint8_t Efficiency = 80;
//extern uint8_t Efficiency_High;
//extern uint8_t Efficiency_Low;
//uint8_t Light_Fre = 0;
//
//void Key_Init(void)
//{
//		RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
//		RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB,ENABLE);
//	  RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC,ENABLE);
//		RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO,ENABLE);
//		
//		GPIO_InitTypeDef  GPIO_InitStructure; 
//		GPIO_InitStructure.GPIO_Mode=GPIO_Mode_IPD;
//		GPIO_InitStructure.GPIO_Pin=GPIO_Pin_12|GPIO_Pin_13|GPIO_Pin_14|GPIO_Pin_15;
//		GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
//		GPIO_Init(GPIOB,&GPIO_InitStructure);
//		
//		GPIO_InitStructure.GPIO_Mode=GPIO_Mode_IPD;
//		GPIO_InitStructure.GPIO_Pin=GPIO_Pin_8;
//		GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
//		GPIO_Init(GPIOA,&GPIO_InitStructure);
//	
//		GPIO_InitStructure.GPIO_Mode=GPIO_Mode_IPU;
//		GPIO_InitStructure.GPIO_Pin=GPIO_Pin_11;
//		GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
//		GPIO_Init(GPIOC,&GPIO_InitStructure);
//		
//		GPIO_InitStructure.GPIO_Mode=GPIO_Mode_Out_PP;
//		GPIO_InitStructure.GPIO_Pin=GPIO_Pin_11;
//		GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
//		GPIO_Init(GPIOC,&GPIO_InitStructure);
//		
//		GPIO_EXTILineConfig(GPIO_PortSourceGPIOB, GPIO_PinSource12);
//		GPIO_EXTILineConfig(GPIO_PortSourceGPIOB, GPIO_PinSource13);
//		GPIO_EXTILineConfig(GPIO_PortSourceGPIOB, GPIO_PinSource14);
//		GPIO_EXTILineConfig(GPIO_PortSourceGPIOB, GPIO_PinSource15);
//		GPIO_EXTILineConfig(GPIO_PortSourceGPIOA, GPIO_PinSource8);
//		GPIO_EXTILineConfig(GPIO_PortSourceGPIOC, GPIO_PinSource10);
//		
//		EXTI_InitTypeDef EXTI_InitStructure;
//		EXTI_InitStructure.EXTI_Line=GPIO_Pin_12|GPIO_Pin_13|GPIO_Pin_14|GPIO_Pin_15|GPIO_Pin_8;
//		EXTI_InitStructure.EXTI_LineCmd=ENABLE;
//		EXTI_InitStructure.EXTI_Mode=EXTI_Mode_Interrupt;
//		EXTI_InitStructure.EXTI_Trigger=EXTI_Trigger_Rising;
//		EXTI_Init(&EXTI_InitStructure);
//		
//		EXTI_InitStructure.EXTI_Line=GPIO_Pin_10;
//		EXTI_InitStructure.EXTI_LineCmd=ENABLE;
//		EXTI_InitStructure.EXTI_Mode=EXTI_Mode_Interrupt;
//		EXTI_InitStructure.EXTI_Trigger=EXTI_Trigger_Falling;
//		EXTI_Init(&EXTI_InitStructure);
//		
//		
//		NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
//		
//		NVIC_InitTypeDef NVIC_InitStructure;
//		NVIC_InitStructure.NVIC_IRQChannel = EXTI15_10_IRQn;
//		NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
//		NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
//		NVIC_InitStructure.NVIC_IRQChannelSubPriority = 2;
//		NVIC_Init(&NVIC_InitStructure);
//		
//		NVIC_InitStructure.NVIC_IRQChannel = EXTI9_5_IRQn;
//		NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
//		NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
//		NVIC_InitStructure.NVIC_IRQChannelSubPriority = 2;
//		NVIC_Init(&NVIC_InitStructure);
//}
//
//
//void EXTI15_10_IRQHandler(void)
//{
//	  if(EXTI_GetITStatus(EXTI_Line10)==SET)
//	  {
//		    TIM2_Init();
//	    	while(TIMER <= 1000){};
//				if(GPIO_ReadInputDataBit(GPIOC,GPIO_Pin_10)==0)
//        {
//					  GPIO_ResetBits(GPIOC,GPIO_Pin_11);
//		   	}
//				TIMER = 0;
//			  TIM2_DISABLE();
//	  		Delay_ms(100);
//				EXTI_ClearITPendingBit(EXTI_Line10);      
//		}
//		
//		if(EXTI_GetITStatus(EXTI_Line12)==SET)
//		{	
//				TIM2_Init();
//				while(TIMER <= Delay_time);
//				TIMER = 0;
//				if(Mode_Flag==1)
//				{
//						if(Efficiency <120)
//						{
//								Efficiency += 10;
//						}
//						else 
//						{
//								Efficiency = 120;
//						}
//				}
//				if(Mode_Flag==2)
//				{
//						if(Current < 0.0030) 
//						{
//								Current += 0.0005;
//						}
//						else 
//						{
//								Current = 0.0030;
//						}
//				}
//				if(Mode_Flag==3)
//				{
//						if(Wave_Frequency <40)  
//						{
//								Wave_Frequency += 5 ;
//						}
//						else 
//						{
//								Wave_Frequency= 40 ;
//						}
//				}
//				if(Mode_Flag==4)
//				{
//						if(Powerdown_time <60)  
//						{
//								Powerdown_time += 10 ;
//						}
//						else 
//						{
//								Powerdown_time = 60 ;
//						}
//				}
//				if(Mode_Flag==8)
//				{
//						if(Light_Fre < 40)  
//						{
//								Light_Fre += 40 ;
//						}
//						else 
//						{
//								Light_Fre = 40 ;
//						}
//				}
//				TIM2_DISABLE();
//				EXTI_ClearITPendingBit(EXTI_Line12);
//	  }
//	
//		if(EXTI_GetITStatus(EXTI_Line13)==SET)
//		{
//				TIM2_Init();
//				while(TIMER <= Delay_time){};
//			  TIMER = 0;
//				if(Mode_Flag==1)
//				{
//						if(Efficiency >80)
//						{
//								Efficiency -= 10;
//						}
//						else 
//						{
//								Efficiency = 80;
//						}
//	    	}
//				if(Mode_Flag==2)
//				{
//						if(Current > 0.0006) 
//						{
//								Current -= 0.0005;
//						}
//						else 
//						{
//								Current = 0.0005;
//						}
//				
//				}
//				if(Mode_Flag==3)
//				{
//						if(Wave_Frequency >5)  
//						{
//								Wave_Frequency -= 5 ;
//						}
//						else 
//						{
//								Wave_Frequency= 5 ;
//						}
//				}
//				if(Mode_Flag==4)
//				{
//						if(Powerdown_time >10)  
//						{
//								Powerdown_time -= 10 ;
//						}
//						else 
//						{
//								Powerdown_time = 10 ;
//						}
//		    }
//				if(Mode_Flag==8)
//				{
//						if(Light_Fre > 0)  
//						{
//								Light_Fre -= 40 ;
//						}
//						else 
//						{
//								Light_Fre = 0 ;
//						}
//				}
//				TIM2_DISABLE();
//				EXTI_ClearITPendingBit(EXTI_Line13);
//    }
//		if(EXTI_GetITStatus(EXTI_Line14)==SET)
//		{
//				TIM2_Init();
//				while(TIMER <= Delay_time);
//				Key_Down += 1;
//				TIMER = 0;
//				TIM2_DISABLE();
//				EXTI_ClearITPendingBit(EXTI_Line14);
//		}
//		if(EXTI_GetITStatus(EXTI_Line15)==SET)
//	  {
//		    TIM2_Init();
//	    	while(TIMER <= Delay_time){};
//        Key_Enter += 1;
//				TIMER = 0;
//        TIM2_DISABLE();
//				EXTI_ClearITPendingBit(EXTI_Line15);      
//		}
//}
//
//void EXTI9_5_IRQHandler(void)
//{
//    if(EXTI_GetITStatus(EXTI_Line8)==SET)
//	  {
//		    TIM2_Init();
//		    while(TIMER <= Delay_time);
//				//Key_Up += 1;
//				if(Mode_Flag!=0)
//				{
//						fanhui_flag=1;
//					  Mode_Flag=0;
//					  EXTI_ClearITPendingBit(EXTI_Line8);	
//            return;					
//				}
//			  Key_Up += 1;
//        TIMER = 0;
//			  TIM2_DISABLE();				
//		    EXTI_ClearITPendingBit(EXTI_Line8);		
//		}
//		
////		if(EXTI_GetITStatus(EXTI_Line6)==SET)
////	  {
////		    TIM2_Init();
////	    	while(TIMER <= 1000){};
////				if(GPIO_ReadInputDataBit(GPIOC,GPIO_Pin_6)==0)
////        {
////					  GPIO_ResetBits(GPIOC,GPIO_Pin_11);
////		   	}
////				TIMER = 0;
////			  TIM2_DISABLE();
////	  		Delay_ms(100);
////				EXTI_ClearITPendingBit(EXTI_Line6);      
////		}
//}
//
//uint8_t Key_Enter_Get(void)	//确认键
//{
//		if(Key_Enter)
//		{
//				Key_Enter = 0;
//				return 1;
//		}
//		return 0;
//}
//
//uint8_t Key_Back_Get(void)	//返回键
//{
//		if(Key_Back)
//		{
//				Key_Back = 0;
//				return 1;
//		}
//		return 0;
//}
//
//uint8_t Key_Up_Get(void)
//{
//		if(Key_Up)
//		{
//				Key_Up = 0;
//				return 1;
//		}
//		return 0;
//}
//
//uint8_t Key_Down_Get(void)
//{
//		if(Key_Down)
//		{
//				Key_Down = 0;
//				return 1;
//		}
//		return 0;
//}
//
//void Key_Reset_All(void)	//清除所有按键标志位
//{
//		Key_Enter = 0;
//		Key_Back = 0;
//		Key_Up = 0;
//		Key_Down = 0;
//}
//
//
//void TIM2_IRQHandler(void)
//{
//		if (TIM_GetITStatus(TIM2, TIM_IT_Update) == SET)
//		{
//			  TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
//				TIMER++;
//		}
//}
