#ifndef __POWER_PROBE_H
#define __POWER_PROBE_H

void Powerprobe_Init(void);
void MalfunctionCheck_Init(void);
uint16_t AD_GetValue(void);
uint8_t Power_Num(void);
uint16_t MalfunctionCheck_GetValue(uint8_t ADC_Channel);

#endif
