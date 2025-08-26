#include "menu.h" 
#include "TPL0501.h"
#include "DAC53401.h"
#include "OLED.h"
#include "delay.h"
#include "Timer.h"
#include "Power_probe.h"
#include "stm32f10x.h"                  // Device header
#include "Key.h"

extern 	float    Current;
extern  uint8_t  Light_LevelData;
extern	uint8_t  Mode_Flag;
extern  uint8_t  Wave_Level;
extern  uint8_t  Wave_Frequency;
extern  uint8_t  fanhui_flag;
extern  uint8_t  Powerdown_time;
extern  uint8_t  Efficiency;
extern  uint8_t  Efficiency_High;
extern  uint8_t  Efficiency_Low;
extern  uint8_t  Light_Fre;
uint8_t  Power_level=3;
uint16_t  Timer_1s = 1;
uint8_t  CountDown;
//extern  uint8_t  Current_Count;

void version_menu(void)
{
    Mode_Flag=6;
    OLED_Clear();
	  OLED_ShowChinese(0,0,"可调控光电刺激");
	  OLED_ShowChar(0,16,'V',OLED_8X16);
	  OLED_ShowNum(8,16,1,1,OLED_8X16); 
	  OLED_ShowChar(16,16,'.',OLED_8X16);
		OLED_ShowNum(24,16,0,1,OLED_8X16); 
  	OLED_ShowString(0,32,"Editor: LYQ",OLED_8X16);
	  OLED_Update();
	  fanhui_flag=0;
    while(1)
		{
		    if(Power_Num()>=71)
				{
						Power_level=3;
				}
				else if(Power_Num()>=41)
				{
						Power_level=2;
				}
				else if(Power_Num()>=11)
				{
						Power_level=1;
				}
				else
				{
				    Power_level=0;
				}
    if(fanhui_flag==1)
		{return;}	
		}
}

void lightchannel_menu(void)
{
	struct option_class option_list[] = {
		{"<<<"},
//		{"波长：810",fanhui},
		{"通道1",guang1_menu},
		{"通道2",guang2_menu},
		{"频率设定",LightFrequence_menu},
		{".."}								//结尾标志,方便自动计算数量
	};
	
	run_menu(option_list);
}

void electricchannel_menu(void)
{
	struct option_class option_list[] = {
		{"<<<"},
		{"电通道1",dian1_menu},
		{"电通道2",dian2_menu},
		{".."}								//结尾标志,方便自动计算数量
	};
	
	run_menu(option_list);
}

void guang1_menu(void)
{
//	  Light2_CurrentSet(0);
	  Mode_Flag=1;
	  Efficiency = 80;
	  OLED_Clear();
	  OLED_ShowChinese(0,0,"光刺激模式");
	  OLED_ShowChinese(0,16,"光强等级");
	  OLED_ShowChinese(0,32,"光强频率");
  	OLED_ShowImage(96,45,15,15,Hourglass);
	  OLED_Update();
	  fanhui_flag=0;
	  DAC53401_WriteReg_Channel1(0xD1,0X01,0XE0);
//
    Timer_1s = 0;
    TIM4_Init();
//
    while(1)
		{
  			if(Timer_1s > (Powerdown_time*60))
				{
				   GPIO_ResetBits(GPIOC,GPIO_Pin_11);
				}
				CountDown = Powerdown_time - (Timer_1s / 60);
//
	      if(Light_Fre == 0)
				{  
	          Light1_Level(Efficiency);
				}
				else if(Light_Fre > 0)
				{
				    Light1_Wave(Light_Fre,Efficiency,0);
				}
	      OLED_ShowNum(80,16,Efficiency,3,OLED_8X16); 
				OLED_ShowNum(80,32,Light_Fre,2,OLED_8X16); 
				OLED_ShowNum(112,44,CountDown,2,OLED_8X16); 
        OLED_Update();
        if(fanhui_flag==1)
				{return;}					
		} 
};

void guang2_menu(void)
{
//	  Light1_CurrentSet(0);
	  Mode_Flag=1;
	  Efficiency = 80;
	  OLED_Clear();
	  OLED_ShowChinese(0,0,"光刺激模式");
	  OLED_ShowChinese(0,16,"光强等级");
	  OLED_ShowChinese(0,32,"光强频率");
	  OLED_ShowImage(96,45,15,15,Hourglass);
	  OLED_Update();
	  fanhui_flag=0;
	  DAC53401_WriteReg_Channel2(0xD1,0X01,0XE0);
//
    Timer_1s = 0;
    TIM4_Init();
//
    while(1)
		{
//			if
  			if(Timer_1s >= (Powerdown_time*60))
				{
				   GPIO_ResetBits(GPIOC,GPIO_Pin_11);
				}
				CountDown = Powerdown_time - (Timer_1s / 60);
//      
				if(Light_Fre == 0)
				{
	          Light2_Level(Efficiency);
					  //Light2_Level(Light_LevelData);
				}
				else if(Light_Fre > 0)
				{
				    Light2_Wave(Light_Fre,Efficiency,0);
				}
	      OLED_ShowNum(80,16,Efficiency,3,OLED_8X16); 
				OLED_ShowNum(80,32,Light_Fre,2,OLED_8X16); 
				OLED_ShowNum(112,44,CountDown,2,OLED_8X16); 
        OLED_Update();
        if(fanhui_flag==1)
				{return;}					
		} 
};

void LightFrequence_menu(void)
{
	  Mode_Flag=8;
	  OLED_Clear();
	  OLED_ShowChinese(0,0,"光刺激模式");
	  OLED_ShowChinese(0,16,"频率设定");
	  OLED_Update();
	  fanhui_flag=0;
    Timer_1s = 0;
//
    while(1)
		{
//
	      OLED_ShowNum(80,16,Light_Fre,2,OLED_8X16); 
        OLED_Update();
        if(fanhui_flag==1)
				{return;}					
		} 
};

void dian1_menu(void)
{
	struct option_class option_list[] = {
		{"<<<"},
		{"直流输出",zhiliuChannel1_menu},	
		{"波形输出",boxingChannel1_menu},	
		{".."}
	};
  	run_menu(option_list);
}

void dian2_menu(void)
{
	struct option_class option_list[] = {
		{"<<<"},
		{"直流输出",zhiliuChannel2_menu},	
		{"波形输出",boxingChannel2_menu},	
		{".."}
  };
	run_menu(option_list);
}

void zhiliuChannel1_menu(void)
{
	  Mode_Flag = 2;
	  OLED_Clear();
	  OLED_ShowChinese(0,0,"直流输出模式");
	  OLED_ShowChinese(0,16,"直流量");
    OLED_ShowImage(96,45,15,15,Hourglass);
	  OLED_Update();
	  fanhui_flag=0;
//
    Timer_1s = 0;
    TIM4_Init();
//
    while(1)
		{
//			
  			if(Timer_1s >= (Powerdown_time*60))
				{
				   GPIO_ResetBits(GPIOC,GPIO_Pin_11);
				}
				CountDown = Powerdown_time - (Timer_1s / 60);
//
	      Write_Channel1_CurrentValue(Current);
	      OLED_ShowFloatNum(64,16,Current,1,4,OLED_8X16);
				OLED_ShowNum(112,44,CountDown,2,OLED_8X16); 
			  OLED_Update();
			  if(fanhui_flag==1)
				{return;}	
		}
}

void zhiliuChannel2_menu(void)
{
	  Mode_Flag = 2;
	  OLED_Clear();
	  OLED_ShowChinese(0,0,"直流输出模式");
	  OLED_ShowChinese(0,16,"直流量");
	  OLED_ShowImage(96,45,15,15,Hourglass);
	  OLED_Update();
   //
    Timer_1s = 0;
    TIM4_Init();
	  fanhui_flag=0;
//
    while(1)
		{
  			if(Timer_1s >= (Powerdown_time*60))
				{
				   GPIO_ResetBits(GPIOC,GPIO_Pin_11);
				}
				CountDown = Powerdown_time - (Timer_1s / 60);
//
	      Write_Channel2_CurrentValue(Current);
	      OLED_ShowFloatNum(64,16,Current,1,4,OLED_8X16);
				OLED_ShowNum(112,44,CountDown,2,OLED_8X16); 
			  OLED_Update();
			  if(fanhui_flag==1)
				{return;}	
		}
}

void boxingChannel1_menu(void)
{
	  Mode_Flag = 3;
	  OLED_Clear();
	  OLED_ShowChinese(0,0,"波形输出模式");
	  OLED_ShowChinese(0,16,"波形频率");
	  OLED_ShowImage(96,45,15,15,Hourglass);
	  OLED_Update();
	  fanhui_flag=0;
    //
    Timer_1s = 0;
    TIM4_Init();
//
    while(1)
		{
  			if(Timer_1s >= (Powerdown_time*60))
				{
				   GPIO_ResetBits(GPIOC,GPIO_Pin_11);
				}
				CountDown = Powerdown_time - (Timer_1s / 60);
//
	      striangle_Channel1_Wave(Wave_Frequency);
			  OLED_ShowNum(80,16,Wave_Frequency,2,OLED_8X16); 
				OLED_ShowNum(112,44,CountDown,2,OLED_8X16); 
			  OLED_Update();
			  if(fanhui_flag==1)
				{return;}	
		}
}

void boxingChannel2_menu(void)
{
	  Mode_Flag = 3;
	  OLED_Clear();
	  OLED_ShowChinese(0,0,"波形输出模式");
	  OLED_ShowChinese(0,16,"波形频率");
	  OLED_ShowImage(96,45,15,15,Hourglass);
	  OLED_Update();
	  fanhui_flag=0;
   //
    Timer_1s = 0;
    TIM4_Init();
//
    while(1)
		{
  			if(Timer_1s >= (Powerdown_time*60))
				{
				   GPIO_ResetBits(GPIOC,GPIO_Pin_11);
				}
				CountDown = Powerdown_time - (Timer_1s / 60);
//
	      striangle_Channel2_Wave(Wave_Frequency);
			  OLED_ShowNum(80,16,Wave_Frequency,2,OLED_8X16); 
				OLED_ShowNum(112,44,CountDown,2,OLED_8X16); 
			  OLED_Update();
			  if(fanhui_flag==1)
				{return;}	
		}
}

void powerdown_menu(void)
{
    Mode_Flag = 4;
	  OLED_Clear();
	  OLED_ShowChinese(0,16,"光电刺激运行时间");
	  OLED_Update();
	  fanhui_flag=0;
    while(1)
		{
		    OLED_ShowNum(56,32,Powerdown_time,2,OLED_8X16);
		   	OLED_Update();
			  if(fanhui_flag==1)
				{return;}
		}


}

void fanhui(void)
{
    return;
}

void TIM4_IRQHandler(void)
{
	if (TIM_GetITStatus(TIM4, TIM_IT_Update) == SET)
	{
		Timer_1s++;
		TIM_ClearITPendingBit(TIM4, TIM_IT_Update);
	}
}
/**********************************************************/
