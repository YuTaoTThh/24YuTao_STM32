#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f10x.h"

/*
 * 纯软件延时（不使用任何定时器、不使用 SysTick 中断）
 * 通过空循环消耗 CPU 时间实现，精度一般，足够按键消抖和普通演示使用
 */

/* 毫秒延时：Delay_a(100) 表示约 100 毫秒 */
void Delay_a(uint32_t ms);

#endif
