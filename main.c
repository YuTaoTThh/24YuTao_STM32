#include "stm32f10x.h"
#include "key.h"
#include "led.h"
#include "beep.h"
#include "delay.h"

/*
 * K1(PA0/EXTI0)：按一下灯亮，再按一下灯灭，上电默认灭
 * K2(PC13/EXTI13)：按一下启动 SOS，再按一下关闭，上电默认关闭
 *
 * 按键改为外部中断驱动：中断里只置事件标志，主循环消费标志翻转状态
 * SOS 时序：三短 + 三长 + 三短（... --- ...）
 * 全程不用定时器（按键用 EXTI 外部中断，延时用纯软件循环）
 */

/* 时间单位（毫秒）。改这一个数就能整体调快/调慢 SOS 节奏 */
#define SOS_UNIT_MS     100

/* K1 点亮时用的颜色：想要白光就改成 LED_WHITE */
#define LED_ON_COLOR    LED_RED

/* 时序表：每一项 = {响或停, 持续多少个时间单位} */
typedef struct
{
    uint8_t beep_on;   /* 1=响, 0=停 */
    uint8_t units;     /* 持续时间 = units * SOS_UNIT_MS */
} SosStep_TypeDef;

static const SosStep_TypeDef sos_table[] =
{
    /* S：三短 ... */
    {1, 1}, {0, 1},
    {1, 1}, {0, 1},
    {1, 1}, {0, 3},        /* 字母间隔 3 单位 */

    /* O：三长 --- */
    {1, 3}, {0, 1},
    {1, 3}, {0, 1},
    {1, 3}, {0, 3},        /* 字母间隔 3 单位 */

    /* S：三短 ... */
    {1, 1}, {0, 1},
    {1, 1}, {0, 1},
    {1, 1}, {0, 7},        /* 一轮结束停 7 单位，再循环 */
};

#define SOS_STEP_NUM  (sizeof(sos_table) / sizeof(sos_table[0]))

/* 状态变量（主循环独占，中断不直接改这些） */
static uint8_t led_on  = 0;    /* 灯开关：0=灭，1=亮，上电默认灭 */
static uint8_t sos_on  = 0;    /* SOS 开关：0=关，1=开，上电默认关 */
static uint8_t step    = 0;    /* 当前播放到时序表的第几步 */

/**
  * @brief  处理按键事件：只有事件标志为 1 时才翻转对应状态
  * @note   事件标志由外部中断置 1，这里读取后立刻清 0，保证一次按下只处理一次
  */
static void KEY_Process(void)
{
    /* ---- K1：切换灯 亮 / 灭 ---- */
    if (g_key1_event)
    {
        g_key1_event = 0;                       /* 清事件，防重复处理 */
        led_on = !led_on;                       /* 状态翻转 */
        LED_SetColor(led_on ? LED_ON_COLOR : LED_OFF);
    }

    /* ---- K2：切换 SOS 启动 / 关闭 ---- */
    if (g_key2_event)
    {
        g_key2_event = 0;                       /* 清事件，防重复处理 */
        sos_on = !sos_on;                       /* 状态翻转 */
        if (sos_on == 0)
        {
            BEEP_OFF();                         /* 关闭时立即停声 */
            step = 0;                           /* 下次启动从头播放 */
        }
    }
}

/**
  * @brief  SOS 播放用的分片延时：每 10ms 处理一次按键事件
  * @note   这样即使 SOS 正在响，按 K1/K2 也能在 10ms 内响应
  */
static void SOS_Delay(uint16_t ms)
{
    while (ms > 10)
    {
        Delay_a(10);
        ms -= 10;
        KEY_Process();                          /* 播放期间随时响应按键 */
        if (sos_on == 0)
        {
            return;                             /* K2 关闭了 SOS，立即退出 */
        }
    }
    if (ms > 0)
    {
        Delay_a(ms);
    }
}

int main(void)
{
    KEY_EXTI_Init();     /* 按键外部中断初始化 */
    LED_Init();          /* RGB 灯初始化（默认全灭） */
    BEEP_Init();         /* 蜂鸣器初始化（默认不响） */

    /* 上电默认全部关闭 */
    LED_SetColor(LED_OFF);
    BEEP_OFF();

    while (1)
    {
        /* 1. 处理外部中断产生的按键事件 */
        KEY_Process();

        /* 2. SOS 运行中：按表走一步 */
        if (sos_on)
        {
            if (sos_table[step].beep_on)
            {
                BEEP_ON();
            }
            else
            {
                BEEP_OFF();
            }

            SOS_Delay((uint16_t)sos_table[step].units * SOS_UNIT_MS);

            if (sos_on)
            {
                step++;
                if (step >= SOS_STEP_NUM)
                {
                    step = 0;
                }
            }
        }
    }
}
