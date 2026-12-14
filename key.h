#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

/*
 * 按键硬件（野火指南者原理图）：
 *   K1 -> KEY1 -> PA0  -> EXTI0
 *   K2 -> KEY2 -> PC13 -> EXTI13（归属 EXTI15_10_IRQn）
 *   按键一端经 1K 电阻接 GPIO，另一端接 3V3，带 4.7K 下拉 + 104 滤波
 *   按下 = 高电平(1)，未按下 = 低电平(0)  => 外部中断用上升沿触发
 */

#define KEY1_GPIO_CLK     RCC_APB2Periph_GPIOA
#define KEY1_GPIO_PORT    GPIOA
#define KEY1_GPIO_PIN     GPIO_Pin_0
#define KEY1_PORT_SOURCE  GPIO_PortSourceGPIOA
#define KEY1_PIN_SOURCE   GPIO_PinSource0
#define KEY1_EXTI_LINE    EXTI_Line0
#define KEY1_EXTI_IRQn    EXTI0_IRQn

#define KEY2_GPIO_CLK     RCC_APB2Periph_GPIOC
#define KEY2_GPIO_PORT    GPIOC
#define KEY2_GPIO_PIN     GPIO_Pin_13
#define KEY2_PORT_SOURCE  GPIO_PortSourceGPIOC
#define KEY2_PIN_SOURCE   GPIO_PinSource13
#define KEY2_EXTI_LINE    EXTI_Line13
#define KEY2_EXTI_IRQn    EXTI15_10_IRQn

#define KEY_ON            1     /* 按下 */
#define KEY_OFF           0     /* 未按下 */

/* 按键"确认时间"（毫秒）：按下后要稳定保持这么久才算一次有效按键
 * 值越大越"不灵敏"，轻碰/抖动不会触发；调小则更灵敏
 * 建议范围 50~300，默认 100ms */
#define KEY_HOLD_MS       100

/* 外部中断置位的事件标志：中断里写 1，主循环读取后清 0
 * 必须加 volatile，否则编译器可能优化掉主循环里的读取 */
extern volatile uint8_t g_key1_event;   /* K1 按下事件 */
extern volatile uint8_t g_key2_event;   /* K2 按下事件 */

void KEY_EXTI_Init(void);

#endif
