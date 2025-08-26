#include "stm32f10x.h"                  // Device header
#include <stdio.h>
#include <stdarg.h>
#include "Store.h"
#include "MyFLASH.h"
#include "Delay.h"
#include "Serial.h"
#include "Device.h"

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
	    	case 0xC006:  break;
	    	case 0xC007:  break;
	    	case 0xC008:  break;
	    	case 0xC009:  break;
	    	case 0xC00A:  Data_Clear();    break;
	    	default: break;
	    }
		Rx_buffer = 0X0000;
	}

	else if(rxlength_s == 10)
	{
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
		for(uint8_t i=0;i<8;i++)
		{
		    Store_Data[(Flash_order - 1)*8 + i] = ((Patient_info[i*2] << 8) | Patient_info[i*2 + 1]);
		}
		Store_Save();
		Serial_SendByte(0xAB);
	    Serial_SendByte(0xCD);
	    Serial_SendByte(0xEF);
	    Serial_SendByte(0x06);
	    Serial_SendByte(0x00);
		if((uint8_t)(MyFLASH_ReadHalfWord(STORE_START_ADDRESS+16*(Flash_order-1)+2)) == Flash_order)
		{
            Serial_SendByte(Flash_order);
		}
		else 
		{
            Serial_SendByte(0xFF);
		}
	    Serial_SendByte(0xDC);
	    Serial_SendByte(0xBA);
		Flash_order ++;
	}
	else if(rxlength_s == 14)
	{
		TIM_Cmd(TIM3,DISABLE);
		TIM_Cmd(TIM5,DISABLE);
        if(Rx_Array_14byte[0]==0xFF)
		{
            if(Rx_Array_14byte[1]==0x01){
                Channel_select = 1;
			}
			else if(Rx_Array_14byte[1]==0x02){
                Channel_select = 2;
			}
			Rx_buffer = (Rx_Array_14byte[2]<<8)|Rx_Array_14byte[3];
            if(Rx_buffer == 0x032A){
                Light_WaveLength = 1;
			}
            if(Rx_buffer == 0x0428){
                Light_WaveLength = 2;
			}
            Frequency_Light = Rx_Array_14byte[5];
			Power_Light = Rx_Array_14byte[7];
			Amp_Electic_int = Rx_Array_14byte[8];
            Amp_Electic_float = (Rx_Array_14byte[9]<<8)|Rx_Array_14byte[10];
			Frequency_Electic = Rx_Array_14byte[12];
			Time_out = Rx_Array_14byte[13];
			Serial_SendString("Device parameter configue ready!");
	        Serial_SendString("Please enter the output command...");
			state_flag = 2;
		}
	}
		
}
