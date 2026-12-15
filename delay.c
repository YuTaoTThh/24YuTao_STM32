#include "delay.h"

/*
 * SysTick 精准延时：SysTick 是 Cortex-M3 内核自带的 24 位系统滴答定时器，
 * 配置为 1ms 中断一次，s_tick_ms 每毫秒加 1，延时用"差值"判断，避免计数溢出出错。
 * 注意：这不是通用定时器 TIM1~TIM7，是内核 SysTick。
 */

/* 滴答计数：每 1ms 加 1，由 SysTick 中断服务函数更新 */
static volatile uint32_t s_tick_ms = 0;

/**
  * @brief  初始化 SysTick，配置为 1ms 中断一次
  * @note   SystemCoreClock 由 system_stm32f10x.c 提供（指南者 = 72MHz）
  *         72MHz / 1000 = 72000 个时钟周期 = 1ms
  */
void Delay_Init(void)
{
    SysTick_Config(SystemCoreClock / 1000);
}

/**
  * @brief  SysTick 中断服务函数：每 1ms 执行一次
  * @note   若 stm32f10x_it.c 中已有同名空函数，必须注释掉，否则重复定义
  */
void SysTick_Handler(void)
{
    s_tick_ms++;
}

/**
  * @brief  毫秒精准延时：Delay_a(100) 即延时 100 毫秒
  * @param  ms 要延时的毫秒数
  */
void Delay_a(uint32_t ms)
{
    uint32_t start = s_tick_ms;          /* 记录起始时刻 */
    while ((s_tick_ms - start) < ms);    /* 差值达到 ms 即退出（差值法可避免溢出问题） */
}

/**
  * @brief  读取当前滴答毫秒数
  */
uint32_t Delay_GetTick(void)
{
    return s_tick_ms;
}
