#include "stm32f10x.h"
#include "RTC.h"
#include "Serial.h"
#include "Delay.h"
#include <stdio.h>
#include <string.h>

// 全局变量
volatile uint8_t RTC_TimeSettingFlag = 0;
RTC_TimeTypeDef CurrentTime = {0, 1, 1, 0, 0, 0, 1}; // 默认时间：2000年1月1日 00:00:00 星期一
volatile uint32_t RTC_TickCount = 0; // 定时器滴答计数

// 月份天数表（非闰年）
static const uint8_t DaysInMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

// 星期名称（如果需要显示星期可以取消注释）
// static const char* WeekdayNames[7] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};

/**
 * @brief  RTC初始化
 * @param  None
 * @retval None
 */
void RTC_Init(void)
{
    // 使能PWR和BKP时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR | RCC_APB1Periph_BKP, ENABLE);
    
    // 使能后备域访问
    PWR_BackupAccessCmd(ENABLE);
    
    // 检查RTC是否已经初始化
    if (BKP_ReadBackupRegister(BKP_DR1) != 0x5050)
    {
        // RTC未初始化，进行初始化
        // 使能LSE时钟
        RCC_LSEConfig(RCC_LSE_ON);
        
        // 等待LSE稳定
        while (RCC_GetFlagStatus(RCC_FLAG_LSERDY) == RESET);
        
        // 选择LSE作为RTC时钟源
        RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);
        
        // 使能RTC时钟
        RCC_RTCCLKCmd(ENABLE);
        
        // 等待RTC寄存器同步
        RTC_WaitForSynchro();
        
        // 等待上一次写操作完成
        RTC_WaitForLastTask();
        
        // 设置RTC预分频器
        // LSE = 32768Hz, 需要分频到1Hz
        // 分频值 = 32768 - 1 = 32767
        RTC_SetPrescaler(32767);
        
        // 等待上一次写操作完成
        RTC_WaitForLastTask();
        
        // 设置RTC计数器初始值
        RTC_SetCounter(0);
        
        // 等待上一次写操作完成
        RTC_WaitForLastTask();
        
        // 标记RTC已初始化
        BKP_WriteBackupRegister(BKP_DR1, 0x5050);
        
        // 设置默认时间
        CurrentTime.year = 0;    // 2000年
        CurrentTime.month = 1;
        CurrentTime.day = 1;
        CurrentTime.hour = 0;
        CurrentTime.minute = 0;
        CurrentTime.second = 0;
        CurrentTime.weekday = 1; // 星期一
        
        Serial_SendString("RTC initialized with default time\n");
    }
    else
    {
        // RTC已初始化，从备份寄存器恢复时间
        CurrentTime.year = (BKP_ReadBackupRegister(BKP_DR2) >> 8) & 0xFF;
        CurrentTime.month = BKP_ReadBackupRegister(BKP_DR2) & 0xFF;
        CurrentTime.day = (BKP_ReadBackupRegister(BKP_DR3) >> 8) & 0xFF;
        CurrentTime.hour = BKP_ReadBackupRegister(BKP_DR3) & 0xFF;
        CurrentTime.minute = (BKP_ReadBackupRegister(BKP_DR4) >> 8) & 0xFF;
        CurrentTime.second = BKP_ReadBackupRegister(BKP_DR4) & 0xFF;
        CurrentTime.weekday = (BKP_ReadBackupRegister(BKP_DR5) >> 8) & 0xFF;
        
        Serial_SendString("RTC restored from backup registers\n");
    }
    
    // 初始化定时器用于RTC更新
    RTC_Timer_Init();
}

/**
 * @brief  设置RTC时间
 * @param  time: 时间结构体指针
 * @retval RTC状态
 */
RTC_StatusTypeDef RTC_SetTime(RTC_TimeTypeDef* time)
{
    // 参数检查
    if (time == NULL) return RTC_INVALID_PARAM;
    if (time->year > 99) return RTC_INVALID_PARAM;
    if (time->month < 1 || time->month > 12) return RTC_INVALID_PARAM;
    if (time->day < 1 || time->day > 31) return RTC_INVALID_PARAM;
    if (time->hour > 23) return RTC_INVALID_PARAM;
    if (time->minute > 59) return RTC_INVALID_PARAM;
    if (time->second > 59) return RTC_INVALID_PARAM;
    
    // 检查日期是否有效
    if (time->day > RTC_GetDaysInMonth(time->month, time->year)) 
        return RTC_INVALID_PARAM;
    
    // 计算星期
    RTC_CalculateWeekday(time);
    
    // 更新当前时间
    CurrentTime = *time;
    
    // 将时间保存到备份寄存器
    RTC_SaveTimeToBackup();
    
    // 重置定时器滴答计数
    RTC_TickCount = 0;
    
    return RTC_OK;
}

/**
 * @brief  获取RTC时间
 * @param  time: 时间结构体指针
 * @retval RTC状态
 */
RTC_StatusTypeDef RTC_GetTime(RTC_TimeTypeDef* time)
{
    if (time == NULL) return RTC_INVALID_PARAM;
    
    // 直接返回当前时间（由定时器中断更新）
    *time = CurrentTime;
    
    return RTC_OK;
}

/**
 * @brief  获取时间字符串
 * @param  timeStr: 时间字符串缓冲区
 * @retval None
 */
void RTC_GetTimeString(char* timeStr)
{
    RTC_TimeTypeDef time;
    RTC_GetTime(&time);
    sprintf(timeStr, "%02d:%02d:%02d", time.hour, time.minute, time.second);
}

/**
 * @brief  获取日期字符串
 * @param  dateStr: 日期字符串缓冲区
 * @retval None
 */
void RTC_GetDateString(char* dateStr)
{
    RTC_TimeTypeDef time;
    RTC_GetTime(&time);
    sprintf(dateStr, "20%02d/%02d/%02d %02d:%02d:%02d", time.year, time.month, time.day, time.hour, time.minute, time.second);
}

/**
 * @brief  判断是否为闰年
 * @param  year: 年份 (00-99)
 * @retval 1: 闰年, 0: 平年
 */
uint8_t RTC_IsLeapYear(uint8_t year)
{
    uint16_t fullYear = 2000 + year;
    return ((fullYear % 4 == 0 && fullYear % 100 != 0) || (fullYear % 400 == 0));
}

/**
 * @brief  获取指定月份的天数
 * @param  month: 月份 (01-12)
 * @param  year: 年份 (00-99)
 * @retval 天数
 */
uint8_t RTC_GetDaysInMonth(uint8_t month, uint8_t year)
{
    if (month < 1 || month > 12) return 0;
    
    if (month == 2 && RTC_IsLeapYear(year))
        return 29;
    else
        return DaysInMonth[month - 1];
}

/**
 * @brief  计算星期
 * @param  time: 时间结构体指针
 * @retval None
 */
void RTC_CalculateWeekday(RTC_TimeTypeDef* time)
{
    // 使用Zeller公式计算星期
    uint16_t y = 2000 + time->year;
    uint8_t m = time->month;
    uint8_t d = time->day;
    
    if (m < 3) {
        m += 12;
        y--;
    }
    
    uint8_t weekday = (d + (13 * (m + 1)) / 5 + (y % 100) + (y % 100) / 4 + (y / 100) / 4 - 2 * (y / 100)) % 7;
    
    // 转换为1-7格式 (1=Monday)
    time->weekday = (weekday + 5) % 7 + 1;
}

/**
 * @brief  RTC时间设置模式
 * @param  None
 * @retval None
 */
void RTC_TimeSettingMode(void)
{
    Serial_SendString("Enter RTC time setting mode\n");
    Serial_SendString("Please send time data in format: YYMMDDHHMMSS\n");
    Serial_SendString("Example: 241201143000 (2024/12/01 14:30:00)\n");
    Serial_SendString("Spaces and tabs will be ignored. Press Enter to confirm or 'q' to quit.\n");
    Serial_SendString("Please enter time: ");
    
    RTC_TimeSettingFlag = 1;
    RTC_ResetErrorCount();  // 重置错误计数器
    
    // 等待时间数据接收
    while (RTC_TimeSettingFlag)
    {
        // 这里的时间数据接收将在串口中断中处理
        Delay_ms(10);
    }
    
    // 解析接收到的数据并设置时间
    // 数据格式：YYMMDDHHMMSS (12字节)
    // 这里需要从串口接收缓冲区获取数据
    // 具体实现将在串口处理函数中完成
}

/**
 * @brief  RTC定时器初始化
 * @param  None
 * @retval None
 */
void RTC_Timer_Init(void)
{
    // 使能TIM6时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM6, ENABLE);
    
    // 配置TIM6 - 1秒中断一次
    // STM32F103: 72MHz/72000=1kHz, 1kHz/1000=1Hz (每1秒中断一次)
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_TimeBaseStructure.TIM_Period = 10000 - 1;  // 自动重装载值 (1000个计数)
    TIM_TimeBaseStructure.TIM_Prescaler = 7200 - 1;  // 预分频器 (72MHz/72000 = 1kHz)
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM6, &TIM_TimeBaseStructure);
    
    // 使能TIM6中断
    TIM_ITConfig(TIM6, TIM_IT_Update, ENABLE);
    
    // 配置NVIC优先级组
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);
    
    // 配置NVIC
    NVIC_InitTypeDef NVIC_InitStructure;
    NVIC_InitStructure.NVIC_IRQChannel = TIM6_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    
    // 启动TIM6
    TIM_Cmd(TIM6, ENABLE);
    
    Serial_SendString("RTC Timer initialized (1 second interval)\n");
}

/**
 * @brief  RTC定时器测试函数
 * @param  None
 * @retval None
 */
void RTC_TestTimer(void)
{
    Serial_SendString("Testing RTC timer...\n");
    Serial_SendString("Current tick count: ");
    
    char tickStr[20];
    sprintf(tickStr, "%lu", RTC_TickCount);
    Serial_SendString(tickStr);
    Serial_SendString("\n");
    
    // 检查定时器配置
    Serial_SendString("Timer configuration:\n");
    sprintf(tickStr, "Period: %d", (int)TIM6->ARR + 1);
    Serial_SendString(tickStr);
    Serial_SendString("\n");
    sprintf(tickStr, "Prescaler: %d", (int)TIM6->PSC + 1);
    Serial_SendString(tickStr);
    Serial_SendString("\n");
    
    // 计算理论中断频率
    uint32_t timerFreq = 72000000 / (TIM6->PSC + 1);
    uint32_t interruptFreq = timerFreq / (TIM6->ARR + 1);
    sprintf(tickStr, "Timer freq: %lu Hz", timerFreq);
    Serial_SendString(tickStr);
    Serial_SendString("\n");
    sprintf(tickStr, "Interrupt freq: %lu Hz", interruptFreq);
    Serial_SendString(tickStr);
    Serial_SendString("\n");
    sprintf(tickStr, "RTC update freq: %lu Hz (should be 1)", interruptFreq);
    Serial_SendString(tickStr);
    Serial_SendString("\n");
    
    // 检查定时器是否运行
    uint32_t counter1 = TIM_GetCounter(TIM6);
    Delay_ms(100);
    uint32_t counter2 = TIM_GetCounter(TIM6);
    
    Serial_SendString("Timer counter test: ");
    sprintf(tickStr, "%lu -> %lu", counter1, counter2);
    Serial_SendString(tickStr);
    Serial_SendString("\n");
}

/**
 * @brief  RTC时间递增函数
 * @param  None
 * @retval None
 */
void RTC_IncrementTime(void)
{
    CurrentTime.second++;
    
    if (CurrentTime.second >= 60)
    {
        CurrentTime.second = 0;
        CurrentTime.minute++;
        
        if (CurrentTime.minute >= 60)
        {
            CurrentTime.minute = 0;
            CurrentTime.hour++;
            
            if (CurrentTime.hour >= 24)
            {
                CurrentTime.hour = 0;
                CurrentTime.day++;
                CurrentTime.weekday = (CurrentTime.weekday % 7) + 1;
                
                uint8_t daysInMonth = RTC_GetDaysInMonth(CurrentTime.month, CurrentTime.year);
                if (CurrentTime.day > daysInMonth)
                {
                    CurrentTime.day = 1;
                    CurrentTime.month++;
                    
                    if (CurrentTime.month > 12)
                    {
                        CurrentTime.month = 1;
                        CurrentTime.year++;
                        
                        if (CurrentTime.year > 99)
                        {
                            CurrentTime.year = 0; // 回到2000年
                        }
                    }
                }
            }
        }
    }
    
    // 保存到备份寄存器
    RTC_SaveTimeToBackup();
}

/**
 * @brief  保存时间到备份寄存器
 * @param  None
 * @retval None
 */
void RTC_SaveTimeToBackup(void)
{
    BKP_WriteBackupRegister(BKP_DR2, (CurrentTime.year << 8) | CurrentTime.month);
    BKP_WriteBackupRegister(BKP_DR3, (CurrentTime.day << 8) | CurrentTime.hour);
    BKP_WriteBackupRegister(BKP_DR4, (CurrentTime.minute << 8) | CurrentTime.second);
    BKP_WriteBackupRegister(BKP_DR5, (CurrentTime.weekday << 8) | 0x00);
}
