#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f10x.h"

/* 初始化滴答计时器 SysTick（1ms 一次中断） */
void Delay_Init(void);

/* 毫秒延时：Delay_a(100) 表示延时 100 毫秒 */
void Delay_a(uint32_t ms);

#endif
