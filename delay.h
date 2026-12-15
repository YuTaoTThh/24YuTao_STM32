#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f10x.h"

/*
 * 基于 SysTick 的精准毫秒延时（系统心跳定时器，1ms 中断一次）
 * 指南者系统时钟 72MHz，SysTick 每 1ms 产生一次中断，s_tick_ms 加 1。
 * 相比之前的软件空循环，SysTick 时基精准，适合红绿灯这类讲究节奏的场合。
 */

/* 初始化 SysTick：1ms 一次中断（SystemCoreClock 由 system_stm32f10x.c 提供） */
void Delay_Init(void);

/* 毫秒延时：Delay_a(100) 表示精准延时 100 毫秒 */
void Delay_a(uint32_t ms);

/* 读取当前滴答毫秒数（供非阻塞计时使用） */
uint32_t Delay_GetTick(void);

#endif
