#include "stm32f10x.h"
#include "led.h"
#include "beep.h"
#include "delay.h"

/*
 * SOS 国际求救信号：三短 + 三长 + 三短（摩尔斯电码 ... --- ...）
 *
 *   短音(dot)  = 1 个时间单位
 *   长音(dash) = 3 个时间单位（短音的 3 倍，符合摩尔斯标准）
 *   符号间隔    = 1 个时间单位
 *   字母间隔    = 3 个时间单位
 *   一轮结束    = 7 个时间单位长停顿，然后自动循环
 *
 * 实现方式：状态机 + 表驱动时序 + 纯软件延时（不使用任何定时器/SysTick）
 */

/* 时间单位（毫秒）。改这一个数就能整体调快/调慢节奏 */
#define SOS_UNIT_MS     100

/* 是否让 RGB 灯随蜂鸣器同步闪烁（响=红灯亮，停=灭）；不需要就改成 0 */
#define SOS_LED_SYNC    1

/* 蜂鸣器状态：响 / 不响 */
typedef enum
{
    BEEP_ST_OFF = 0,   /* 不响 */
    BEEP_ST_ON         /* 响 */
} BeepState_TypeDef;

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
    {1, 1}, {0, 3},        /* 最后一个点后，字母间隔 3 单位 */

    /* O：三长 --- */
    {1, 3}, {0, 1},
    {1, 3}, {0, 1},
    {1, 3}, {0, 3},        /* 字母间隔 3 单位 */

    /* S：三短 ... */
    {1, 1}, {0, 1},
    {1, 1}, {0, 1},
    {1, 1}, {0, 7},        /* 一轮结束后停顿 7 单位，再从头循环 */
};

#define SOS_STEP_NUM  (sizeof(sos_table) / sizeof(sos_table[0]))

int main(void)
{
    uint8_t step = 0;                 /* 当前执行到时序表的第几步 */
    BeepState_TypeDef beep_state;

    LED_Init();     /* RGB 灯初始化（默认全灭） */
    BEEP_Init();    /* 蜂鸣器初始化（默认不响） */

    while (1)
    {
        /* 1. 查表得到当前步骤应该"响"还是"停"，更新状态 */
        beep_state = (sos_table[step].beep_on != 0) ? BEEP_ST_ON : BEEP_ST_OFF;

        /* 2. 状态机：根据当前状态执行动作 */
        switch (beep_state)
        {
            case BEEP_ST_ON:
                BEEP_ON();                             /* 响 */
#if SOS_LED_SYNC
                LED_SetColor(LED_RED);                 /* 同步亮红灯 */
#endif
                break;

            case BEEP_ST_OFF:
            default:
                BEEP_OFF();                            /* 停 */
#if SOS_LED_SYNC
                LED_SetColor(LED_OFF);                 /* 同步熄灭 */
#endif
                break;
        }

        /* 3. 保持当前状态一段时间（纯软件延时，不用定时器） */
        Delay_a((uint32_t)sos_table[step].units * SOS_UNIT_MS);

        /* 4. 推进到下一步；走到末尾就回到开头，循环播放 SOS */
        step++;
        if (step >= SOS_STEP_NUM)
        {
            step = 0;
        }
    }
}
