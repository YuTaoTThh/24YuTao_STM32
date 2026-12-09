#include "stm32f10x.h"
#include "key.h"
#include "led.h"
#include "beep.h"
#include "delay.h"

/*
 * K1(PA0)：按一下灯亮，再按一下灯灭，上电默认灭
 * K2(PC13)：按一下启动 SOS 求救信号，再按一下关闭，上电默认关闭
 *
 * SOS 时序：三短 + 三长 + 三短（摩尔斯电码 ... --- ...）
 *   短音=1 单位，长音=3 单位，符号间隔=1 单位，字母间隔=3 单位，一轮结束停 7 单位
 *
 * 实现：状态机 + 表驱动时序 + 纯软件延时，不使用任何定时器/SysTick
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

/**
  * @brief  带按键检测的延时：每 20ms 检测一次 K2，便于播放中及时关闭 SOS
  * @param  ms      要延时的毫秒数
  * @param  sos_on  SOS 运行标志的指针，检测到 K2 时会被清零
  */
static void SOS_Delay(uint16_t ms, uint8_t *sos_on)
{
    while (ms > 20)
    {
        Delay_a(20);
        ms -= 20;
        /* 播放期间按 K2：立即停止并关蜂鸣器 */
        if (KEY_Scan(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == KEY_ON)
        {
            *sos_on = 0;
            BEEP_OFF();
            return;
        }
    }
    if (ms > 0)
    {
        Delay_a(ms);
    }
}

int main(void)
{
    uint8_t step    = 0;    /* 当前播放到时序表的第几步 */
    uint8_t led_on  = 0;    /* 灯开关：0=灭，1=亮，上电默认灭 */
    uint8_t sos_on  = 0;    /* SOS 开关：0=关，1=开，上电默认关 */

    KEY_Init();     /* 按键初始化 */
    LED_Init();     /* RGB 灯初始化（默认全灭） */
    BEEP_Init();    /* 蜂鸣器初始化（默认不响） */

    /* 上电默认全部关闭 */
    LED_SetColor(LED_OFF);
    BEEP_OFF();

    while (1)
    {
        /* ---- K1(PA0)：切换灯 亮 / 灭 ---- */
        if (KEY_Scan(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == KEY_ON)
        {
            led_on = !led_on;                       /* 状态翻转 */
            LED_SetColor(led_on ? LED_ON_COLOR : LED_OFF);
        }

        /* ---- K2(PC13)：切换 SOS 启动 / 关闭 ---- */
        if (KEY_Scan(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == KEY_ON)
        {
            sos_on = !sos_on;                       /* 状态翻转 */
            if (sos_on == 0)
            {
                BEEP_OFF();                         /* 关闭时立即停声 */
                step = 0;                           /* 下次启动从头播放 */
            }
        }

        /* ---- SOS 运行中：按表走一步 ---- */
        if (sos_on)
        {
            /* 状态机：根据当前步骤决定响 / 停 */
            if (sos_table[step].beep_on)
            {
                BEEP_ON();
            }
            else
            {
                BEEP_OFF();
            }

            /* 保持当前状态，期间持续检测 K2 以便及时关闭 */
            SOS_Delay((uint16_t)sos_table[step].units * SOS_UNIT_MS, &sos_on);

            /* 推进到下一步；走到末尾回到开头循环 */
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
