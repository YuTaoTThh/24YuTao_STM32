#ifndef __BEEP_H
#define __BEEP_H

#include "stm32f10x.h"

/*
 * 蜂鸣器硬件（野火指南者原理图）：
 *   3V3 -> BEEP1(有源蜂鸣器) -> Q4(C)  Q4(E)->GND
 *   Q4 为 NPN 三极管(S8050)，基极 B 经 R19(1K) 接 PA8，R12(10K) 下拉
 *   结论：PA8 输出高电平 -> Q4 导通 -> 蜂鸣器响；低电平 -> 不响
 */

#define BEEP_GPIO_PORT     GPIOA
#define BEEP_GPIO_CLK      RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN      GPIO_Pin_8

/* 电平宏，方便状态机里直接调用 */
#define BEEP_ON()          GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)    /* 响 */
#define BEEP_OFF()         GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)  /* 不响 */

void BEEP_Init(void);

#endif
