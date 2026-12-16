#include "delay.h"

/*
 * FreeRTOS 下的延时实现：
 *   SysTick 由 FreeRTOS 内核接管，作为系统 tick（1ms）。本文件不再定义
 *   SysTick_Handler（否则与 port.c 的 xPortSysTickHandler 重复定义）。
 *
 *   Delay_a() 分两种情况：
 *     1) 调度器已启动 -> vTaskDelay(ms)，任务阻塞让出 CPU（推荐）
 *     2) 调度器未启动 -> 软件空循环（LCD_Init 上电复位等在启动调度器前调用）
 */

/* 调度器未启动时的软件毫秒延时（72MHz 标定，约 1ms/次） */
static void Delay_a_sw(uint32_t ms)
{
    volatile uint32_t i;
    while (ms--)
    {
        i = SystemCoreClock / 8000;   /* 72MHz/8000 = 9000，约 1ms */
        while (i--);
    }
}

/** 兼容旧接口：FreeRTOS 下无需配置 SysTick（内核启动调度器时自动配置） */
void Delay_Init(void)
{
    /* nothing to do */
}

/**
  * @brief  毫秒延时
  * @note   调度器运行 -> vTaskDelay（精准、让出 CPU）；未运行 -> 软件循环
  */
void Delay_a(uint32_t ms)
{
    if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
    {
        vTaskDelay(ms);              /* 1 tick = 1ms */
    }
    else
    {
        Delay_a_sw(ms);
    }
}

/**
  * @brief  微秒延时（软件循环，供 DHT11 单总线时序使用）
  * @note   72MHz 下 SystemCoreClock/8000000 = 9，约 1us 一次循环
  */
void Delay_us(uint32_t us)
{
    volatile uint32_t i;
    while (us--)
    {
        i = SystemCoreClock / 8000000;   /* 9，约 1us */
        while (i--);
    }
}

/**
  * @brief  读取系统 tick 毫秒数（1 tick = 1ms）
  */
uint32_t Delay_GetTick(void)
{
    return (uint32_t)xTaskGetTickCount();
}
