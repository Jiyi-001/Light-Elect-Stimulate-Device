#ifndef __DAC53401_H
#define __DAC53401_H

void DAC53401_Init(void);
void DAC53401_WriteReg_Channel1(uint8_t RegAddress, uint8_t MSDB,uint8_t LSDB);
uint16_t DAC53401_ReadReg_Channel1(uint8_t RegAddress);
void DAC53401_WriteReg_Channel2(uint8_t RegAddress, uint8_t MSDB,uint8_t LSDB);
uint16_t DAC53401_ReadReg_Channel2(uint8_t RegAddress);
void Light1_Level(uint8_t Efficiency,uint16_t Light_WaveLength);
void Light2_Level(uint8_t Efficiency,uint16_t Light_WaveLength);

#endif
