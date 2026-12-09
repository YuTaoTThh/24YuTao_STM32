#include "stm32f10x.h"
#include "beep.h"
#include "led.h"
#include "delay.h"

/* ===== RGB 灯状态机：红 -> 绿 -> 蓝 -> 白，循环 ===== */
typedef enum
{
    LED_ST_RED = 0,   /* 状态1：红 */
    LED_ST_GREEN,     /* 状态2：绿 */
    LED_ST_BLUE,      /* 状态3：蓝 */
    LED_ST_WHITE      /* 状态4：白（红绿蓝全亮） */
} LedState_TypeDef;

/* 每个灯状态持续的时间（毫秒），可自行修改 */
#define LED_STEP_MS      500      /* 每种颜色保持 500ms */

/* 蜂鸣器响/停交替的半周期（毫秒） */
#define BEEP_HALF_MS     500      /* 响 500ms、停 500ms 交替 */

int main(void)
{
    LedState_TypeDef led_state = LED_ST_RED;   /* 灯初始状态：红 */
    uint8_t beep_on = 0;                       /* 蜂鸣器当前是否响 */

    /* 各自记录上次动作时刻，用差值判断，互不阻塞 */
    uint32_t led_tick  = 0;
    uint32_t beep_tick = 0;

    Delay_Init();   /* 滴答计时器初始化 */
    BEEP_Init();    /* 蜂鸣器 GPIO 初始化 */
    LED_Init();     /* RGB 灯 GPIO 初始化 */

    while (1)
    {
        uint32_t now = Delay_GetTick();

        /* ---- 状态机 1：RGB 灯依次 红->绿->蓝->白 ---- */
        if ((now - led_tick) >= LED_STEP_MS)
        {
            led_tick = now;                    /* 更新时间戳 */

            switch (led_state)
            {
                case LED_ST_RED:
                    LED_SetColor(LED_RED);       /* 亮红 */
                    led_state = LED_ST_GREEN;    /* 下一状态：绿 */
                    break;
                case LED_ST_GREEN:
                    LED_SetColor(LED_GREEN);     /* 亮绿 */
                    led_state = LED_ST_BLUE;     /* 下一状态：蓝 */
                    break;
                case LED_ST_BLUE:
                    LED_SetColor(LED_BLUE);      /* 亮蓝 */
                    led_state = LED_ST_WHITE;    /* 下一状态：白 */
                    break;
                case LED_ST_WHITE:
                    LED_SetColor(LED_WHITE);     /* 亮白（三色全亮） */
                    led_state = LED_ST_RED;      /* 回到红，循环 */
                    break;
                default:
                    led_state = LED_ST_RED;
                    break;
            }
        }

        /* ---- 状态机 2：蜂鸣器响 / 不响 交替 ---- */
        if ((now - beep_tick) >= BEEP_HALF_MS)
        {
            beep_tick = now;                   /* 更新时间戳 */
            beep_on = !beep_on;                /* 状态翻转 */

            if (beep_on)
                BEEP_ON();                     /* 响 */
            else
                BEEP_OFF();                    /* 不响 */
        }
    }
}
