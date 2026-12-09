#include "delay.h"

/*
 * 纯软件延时：不使用 SysTick，也不使用任何通用/高级定时器。
 * 原理：让 CPU 反复执行空循环消耗时钟周期达到延时目的。
 * 指南者系统时钟 72MHz，下面内层循环按经验值标定约 1ms，
 * 精度不高但对按键消抖和普通闪烁演示足够。
 */
void Delay_a(uint32_t ms)
{
    volatile uint32_t i;   /* volatile 防止编译器把空循环优化掉 */

    while (ms--)
    {
        i = 8000;          /* 72MHz 下约 1ms，可按需微调 */
        while (i--);
    }
}
