#include "key.h"
#include "delay.h"

/* 按键事件标志：中断里置 1，主循环读取后清 0 */
volatile uint8_t g_key1_event = 0;
volatile uint8_t g_key2_event = 0;

/**
  * @brief  按键外部中断初始化
  *         K1(PA0) -> EXTI0，K2(PC13) -> EXTI13，上升沿触发（按下为高电平）
  * @note   中断里的按键确认时间用 Delay_a()（SysTick 精准 1ms 延时）实现
  *         灵敏度和消抖都由 KEY_HOLD_MS 一个宏控制，改大=更不灵敏
  */
void KEY_EXTI_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    EXTI_InitTypeDef EXTI_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 1. 使能 AFIO（外部中断线映射必须） + GPIOA + GPIOC 时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO | KEY1_GPIO_CLK | KEY2_GPIO_CLK, ENABLE);

    /* 2. 设置 NVIC 优先级分组（整个系统设置一次即可） */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    /* 3. GPIO 配浮空输入（外部已有 4.7K 下拉，按下接 3V3） */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Pin   = KEY1_GPIO_PIN;
    GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin   = KEY2_GPIO_PIN;
    GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);

    /* 4. 把 GPIO 引脚映射到外部中断线 */
    GPIO_EXTILineConfig(KEY1_PORT_SOURCE, KEY1_PIN_SOURCE);   /* PA0 -> EXTI0 */
    GPIO_EXTILineConfig(KEY2_PORT_SOURCE, KEY2_PIN_SOURCE);   /* PC13 -> EXTI13 */

    /* 5. EXTI 初始化：中断模式、上升沿触发、使能 */
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;    /* 按下=高电平 */
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;

    EXTI_InitStructure.EXTI_Line = KEY1_EXTI_LINE;
    EXTI_Init(&EXTI_InitStructure);

    EXTI_InitStructure.EXTI_Line = KEY2_EXTI_LINE;
    EXTI_Init(&EXTI_InitStructure);

    /* 6. NVIC 使能两个中断通道 */
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;

    NVIC_InitStructure.NVIC_IRQChannel = KEY1_EXTI_IRQn;      /* EXTI0 */
    NVIC_Init(&NVIC_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = KEY2_EXTI_IRQn;      /* EXTI15_10 */
    NVIC_Init(&NVIC_InitStructure);
}

/**
  * @brief  K1 外部中断服务函数：PA0 -> EXTI0
  * @note   若 stm32f10x_it.c 里有同名空函数，必须注释掉，否则重复定义报错
  */
void EXTI0_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY1_EXTI_LINE) != RESET)
    {
        Delay_a(KEY_HOLD_MS);                          /* 确认时间：按住足够久才算一次 */
        if (GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == KEY_ON)
        {
            g_key1_event = 1;                          /* 只置事件，不直接控灯 */
        }
        /* 等待松开，避免一次长按重复触发 */
        while (GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == KEY_ON);
        EXTI_ClearITPendingBit(KEY1_EXTI_LINE);        /* 清中断标志 */
    }
}

/**
  * @brief  K2 外部中断服务函数：PC13 -> EXTI15_10
  * @note   若 stm32f10x_it.c 里有同名空函数，必须注释掉，否则重复定义报错
  */
void EXTI15_10_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY2_EXTI_LINE) != RESET)
    {
        Delay_a(KEY_HOLD_MS);                          /* 确认时间：按住足够久才算一次 */
        if (GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == KEY_ON)
        {
            g_key2_event = 1;                          /* 只置事件，不直接控蜂鸣器 */
        }
        while (GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == KEY_ON);
        EXTI_ClearITPendingBit(KEY2_EXTI_LINE);        /* 清中断标志 */
    }
}
