#include "stm32f10x.h"                  // Device header
#include "MyI2C.h"
#include "DAC53401_Reg.h"
#include "Timer.h"
#include "Delay.h"

#define DAC53401_ADDRESS		0x90 //A0����AGND

uint16_t I_Step_Delay = 0;
uint16_t Dac_data;
uint16_t DAC_temp;
extern uint8_t Efficiency;
uint8_t Efficiency_High;
uint8_t Efficiency_Low;
extern uint8_t Light_Fre;

void DAC53401_WriteReg_Channel1(uint8_t RegAddress, uint8_t MSDB,uint8_t LSDB)
{
	MyI2C_Start_2();
	MyI2C_SendByte_2(DAC53401_ADDRESS);
	MyI2C_ReceiveAck_2();
	MyI2C_SendByte_2(RegAddress);
	MyI2C_ReceiveAck_2();
	MyI2C_SendByte_2(MSDB);
	MyI2C_ReceiveAck_2();
	MyI2C_SendByte_2(LSDB);
	MyI2C_ReceiveAck_2();
	MyI2C_Stop_2();
}

uint16_t DAC53401_ReadReg_Channel1(uint8_t RegAddress)
{
	uint16_t Data;
	uint8_t Data_H,Data_L;
	
	MyI2C_Start_2();
	MyI2C_SendByte_2(DAC53401_ADDRESS);
	MyI2C_ReceiveAck_2();
	MyI2C_SendByte_2(RegAddress);
	MyI2C_ReceiveAck_2();
	
	MyI2C_Start_2();
	MyI2C_SendByte_2(DAC53401_ADDRESS | 0x01);
	MyI2C_ReceiveAck_2();
	Data_H = MyI2C_ReceiveByte_2();
	MyI2C_SendAck_2(0);
	Data_L = MyI2C_ReceiveByte_2();
	MyI2C_SendAck_2(0);
	MyI2C_Stop_2();
	
	Data = (Data_H << 0x08) | Data_L ;
	return Data;
}

void DAC53401_WriteReg_Channel2(uint8_t RegAddress, uint8_t MSDB,uint8_t LSDB)
{
	MyI2C_Start_3();
	MyI2C_SendByte_3(DAC53401_ADDRESS);
	MyI2C_ReceiveAck_3();
	MyI2C_SendByte_3(RegAddress);
	MyI2C_ReceiveAck_3();
	MyI2C_SendByte_3(MSDB);
	MyI2C_ReceiveAck_3();
	MyI2C_SendByte_3(LSDB);
	MyI2C_ReceiveAck_3();
	MyI2C_Stop_3();
}

uint16_t DAC53401_ReadReg_Channel2(uint8_t RegAddress)
{
	uint16_t Data;
	uint8_t Data_H,Data_L;
	
	MyI2C_Start_3();
	MyI2C_SendByte_3(DAC53401_ADDRESS);
	MyI2C_ReceiveAck_3();
	MyI2C_SendByte_3(RegAddress);
	MyI2C_ReceiveAck_3();
	
	MyI2C_Start_3();
	MyI2C_SendByte_3(DAC53401_ADDRESS | 0x01);
	MyI2C_ReceiveAck_3();
	Data_H = MyI2C_ReceiveByte_3();
	MyI2C_SendAck_3(0);
	Data_L = MyI2C_ReceiveByte_3();
	MyI2C_SendAck_3(0);
	MyI2C_Stop_3();
	
	Data = (Data_H << 0x08) | Data_L ;
	return Data;
}

void DAC53401_Init(void)
{
	MyI2C_Init();
}

void Light1_Level(uint8_t Efficiency,uint16_t Light_WaveLength)
{
    float Light_Current;
    if(Light_WaveLength == 1)
	{
    Light_Current = (Efficiency - 80) / 10 * 0.0016 + 0.0124;
	}
	else if(Light_WaveLength == 2)
	{
    Light_Current = (Efficiency - 80) / 10 * 0.0016 + 0.0124;
	}
	Dac_data = Light_Current * 11284;
    DAC53401_WriteReg_Channel1(DAC_DATA,Dac_data >> 8,Dac_data);
	DAC_temp=DAC53401_ReadReg_Channel1(DAC_DATA);
}

void Light2_Level(uint8_t Efficiency,uint16_t Light_WaveLength)
{
    float Light_Current;
    if(Light_WaveLength == 1)
	{
    Light_Current = (Efficiency - 80) / 10 * 0.0016 + 0.0124;
	}
	else if(Light_WaveLength == 2)
	{
    Light_Current = (Efficiency - 80) / 10 * 0.0016 + 0.0124;
	}
	Dac_data = Light_Current * 11284;
    DAC53401_WriteReg_Channel2(DAC_DATA,Dac_data >> 8,Dac_data);
	DAC_temp=DAC53401_ReadReg_Channel2(DAC_DATA);
}

