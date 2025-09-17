#ifndef    __SERIAL_H
#define    __SERIAL_H

void Serial_Init(void);
void Serial_SendByte(uint8_t Byte);
void Serial_SendArray(uint8_t *Array, uint16_t Length);
void Serial_SendString(char *String);
uint32_t Serial_Pow(uint32_t X, uint32_t Y);
void Serial_SendNumber(uint32_t Number, uint8_t Length);
uint8_t Serial_GetRxFlag(void);
uint8_t Serial_GetRxErrorFlag(void);
void Rx_errortip(uint8_t errorflag);
uint8_t Serial_GetRxData(void);
void USART1_IRQHandler(void);
void Uart_cmd(void);
void RTC_TimeSettingMode(void);
void RTC_GetCurrentTime(void);
void RTC_ResetErrorCount(void);
uint8_t Config_Validation_Check(void);
void Send_Config_Response(uint8_t result);
uint8_t Patient_Data_Validation_Check(void);
void Send_Patient_Data_Response(uint8_t result);
uint8_t Data_Clear_Validation_Check(void);
void Send_Data_Clear_Response(uint8_t result);
void Query_All_Patient_Info(void);
void Send_Single_Patient_Info(uint8_t patient_index);
void Send_Treatment_Start_Time(void);
void Send_Treatment_End_Time(void);


#endif
