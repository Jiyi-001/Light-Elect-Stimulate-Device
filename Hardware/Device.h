#ifndef __DEVICE_H
#define __DEVICE_H

#define   Device_ID   ((uint8_t)0x01)
//此处定义该套设备装配何种波长的光
#define   Light_Wavelength    ((uint16_t)0x032A)    //810波长
//#define   Light_Wavelength    ((uint16_t)0x032A)    //1064波长

void Send_ID(void);
void Send_Battery(void);
void Data_check(void);
void Mode_Set(void);
uint8_t OverFlow_Flag(void);
void Device_state(void);
void Data_Clear(void);


#endif
