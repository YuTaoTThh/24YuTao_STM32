#include "delay.h"

/* 滴答计数：每 1ms 加 1，由 SysTick 中断服务函数更新 */
static volatile uint32_t s_tick_ms = 0;

/**
  * @brief  初始化滴答计时器 SysTick，配置为 1ms 中断一次
  * @note   SystemCoreClock 由 system_stm32f10x.c 提供（指南者=72MHz）
  */
void Delay_Init(void)
{
    /* 72MHz / 1000 = 72000 个时钟周期 = 1ms */
    SysTick_Config(SystemCoreClock / 1000);
}

/**
  * @brief  SysTick 中断服务函数：每 1ms 执行一次
  * @note   若 stm32f10x_it.c 中已有同名空函数，请将其注释掉，否则会重复定义
  */
void SysTick_Handler(void)
{
    s_tick_ms++;
}

/**
  * @brief  毫秒延时：Delay_a(100) 即延时 100 毫秒
  * @param  ms 要延时的毫秒数
  */
void Delay_a(uint32_t ms)
{
    uint32_t start = s_tick_ms;          /* 记录起始时刻 */
    while ((s_tick_ms - start) < ms);    /* 差值达到 ms 即退出（用差值可避免溢出问题） */
}

/**
  * @brief  获取当前滴答毫秒数
  * @note   配合"记录上次时间 + 差值判断"可实现非阻塞定时，
  *         让蜂鸣器和 RGB 灯各自独立计时、互不耽误
  */
uint32_t Delay_GetTick(void)
{
    return s_tick_ms;
}
