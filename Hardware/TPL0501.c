#include "stm32f10x.h"                  // Device header
#include "MySPI.h"
#include "Delay.h"
#include "Timer.h"

void TPL0501_Init(void)
{
    MySPI_Init();
}

void Write_Channel1_CurrentValue(uint8_t Amp_Electic_int,uint16_t Amp_Electic_float)
{
	uint16_t Current_uA =  Amp_Electic_int * 1000 + Amp_Electic_float;
	uint32_t Resistance = 24960000/Current_uA;
	uint8_t ResistanceCode = (Resistance << 8) / 100000;
    MySPI_Start_Channel1();
	MySPI_SendByte_Channel1(0x80);
	MySPI_SendByte_Channel1(ResistanceCode);
	MySPI_Stop_Channel1();
}

//void Write_Channel1_CurrentValue(float CurrentValue)
//{
//	uint32_t Resistance = 24.96/CurrentValue;
//	uint8_t ResistanceCode = (Resistance << 8) / 100000;
//    MySPI_Start_Channel1();
//	MySPI_SendByte_Channel1(0x80);
//	MySPI_SendByte_Channel1(ResistanceCode);
//	MySPI_Stop_Channel1();
//}

void Write_Channel2_CurrentValue(uint8_t Amp_Electic_int,uint16_t Amp_Electic_float)
{
	uint16_t Current_uA =  Amp_Electic_int * 1000 + Amp_Electic_float;
	uint32_t Resistance = 24960000/Current_uA;
	uint8_t ResistanceCode = (Resistance << 8) / 100000;
    MySPI_Start_Channel2();
	MySPI_SendByte_Channel2(0x80);
	MySPI_SendByte_Channel2(ResistanceCode);
	MySPI_Stop_Channel2();
}

//void Write_Channel2_CurrentValue(float CurrentValue)
//{
//	uint32_t Resistance = 24.96/CurrentValue;
//	uint8_t ResistanceCode = (Resistance << 8) / 100000;
//    MySPI_Start_Channel2();
//	MySPI_SendByte_Channel2(0x80);
//	MySPI_SendByte_Channel2(ResistanceCode);
//    MySPI_Stop_Channel2();
//}

//void striangle_Channel1_Wave(uint8_t Fre)
//{
//	uint8_t i=0;
//	float Current = 0.0005;
//	for(i=0;i<20;i++)
//	{	    
//		Current += 0.0001;
//		Write_Channel1_CurrentValue(Current);
//		TIM3_Init();
//		while(TIMER <= 10000/Fre); //21500/Fre
//		TIMER = 0;
//		TIM3_DISABLE();
//	}
//	for(i=0;i<20;i++)
//	{	    
//		Current -= 0.0001;
//		Write_Channel1_CurrentValue(Current);
//		TIM3_Init();
//		while(TIMER <= 10000/Fre);
//		TIMER = 0;
//		TIM3_DISABLE();
//	}
//}
//
//void striangle_Channel2_Wave(uint8_t Fre)
//{
//	uint8_t i=0;
//	float Current = 0.0005;
//	for(i=0;i<20;i++)
//	{	    
//		Current += 0.0001;
//		Write_Channel2_CurrentValue(Current);
//		TIM3_Init();
//		while(TIMER <= 10000/Fre); //21500/Fre
//		TIMER = 0;
//		TIM3_DISABLE();
//	}
//	for(i=0;i<20;i++)
//	{	    
//		Current -= 0.0001;
//		Write_Channel2_CurrentValue(Current);
//		TIM3_Init();
//		while(TIMER <= 10000/Fre);
//		TIMER = 0;
//		TIM3_DISABLE();
//	}
//}

//void TIM3_IRQHandler(void)
//{
//	if (TIM_GetITStatus(TIM3, TIM_IT_Update) == SET)
//	{
//		TIMER++;
//		TIM_ClearITPendingBit(TIM3, TIM_IT_Update);
//	}
//}
