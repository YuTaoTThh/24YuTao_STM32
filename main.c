#include "stm32f10x.h"
#include "beep.h"
#include "delay.h"

/* ===== 状态机定义：蜂鸣器只有两个状态 ===== */
typedef enum
{
    BEEP_STATE_OFF = 0,   /* 状态1：不响 */
    BEEP_STATE_ON         /* 状态2：响   */
} BeepState_TypeDef;

/* 每个状态持续的时间（毫秒），可自行修改 */
#define BEEP_OFF_TIME_MS   500      /* 不响 500ms */
#define BEEP_ON_TIME_MS    500      /* 响   500ms */

int main(void)
{
    /* 初始状态：不响 */
    BeepState_TypeDef beep_state = BEEP_STATE_OFF;

    /* 先初始化滴答延时和蜂鸣器 GPIO */
    Delay_Init();
    BEEP_Init();

    while (1)
    {
        /* 状态机：根据当前状态执行动作 + 切换状态 */
        switch (beep_state)
        {
            case BEEP_STATE_OFF:
                BEEP_OFF();                    /* 动作：关闭蜂鸣器 */
                Delay_a(BEEP_OFF_TIME_MS);     /* 保持 500ms */
                beep_state = BEEP_STATE_ON;    /* 切换到"响"状态 */
                break;

            case BEEP_STATE_ON:
                BEEP_ON();                     /* 动作：打开蜂鸣器 */
                Delay_a(BEEP_ON_TIME_MS);      /* 保持 500ms */
                beep_state = BEEP_STATE_OFF;   /* 切回"不响"状态 */
                break;

            default:
                beep_state = BEEP_STATE_OFF;
                break;
        }
    }
}
