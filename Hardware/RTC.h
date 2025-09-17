#ifndef __RTC_H
#define __RTC_H

#include "stm32f10x.h"
#include <stdint.h>

// RTC时间结构体
typedef struct {
    uint8_t year;    // 年份 (00-99, 表示2000-2099)
    uint8_t month;   // 月份 (01-12)
    uint8_t day;     // 日期 (01-31)
    uint8_t hour;    // 小时 (00-23)
    uint8_t minute;  // 分钟 (00-59)
    uint8_t second;  // 秒 (00-59)
    uint8_t weekday; // 星期 (01-07, 1=Monday)
} RTC_TimeTypeDef;

// RTC状态枚举
typedef enum {
    RTC_OK = 0,
    RTC_ERROR = 1,
    RTC_INVALID_PARAM = 2
} RTC_StatusTypeDef;

// 函数声明
void RTC_Init(void);
RTC_StatusTypeDef RTC_SetTime(RTC_TimeTypeDef* time);
RTC_StatusTypeDef RTC_GetTime(RTC_TimeTypeDef* time);
void RTC_GetTimeString(char* timeStr);
void RTC_GetDateString(char* dateStr);
uint8_t RTC_IsLeapYear(uint8_t year);
uint8_t RTC_GetDaysInMonth(uint8_t month, uint8_t year);
void RTC_CalculateWeekday(RTC_TimeTypeDef* time);
void RTC_TimeSettingMode(void);
void RTC_Timer_Init(void);
void RTC_IncrementTime(void);
void RTC_SaveTimeToBackup(void);
void RTC_TestTimer(void);

// 外部变量声明
extern volatile uint8_t RTC_TimeSettingFlag;
extern RTC_TimeTypeDef CurrentTime;
extern volatile uint32_t RTC_TickCount;

#endif
