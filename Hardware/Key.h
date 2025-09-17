#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

// 函数声明
void Key_Init(void);
void Key_Start_Treatment(void);
void Key_Stop_Treatment(void);
void Key_EXTI15_Handler(void);

#endif