#include "systick.h"
#include "stm32f767.h"

static volatile uint32_t s_ticks;

/** 覆盖 startup.c 里那个 weak 的默认处理函数 */
void SysTick_Handler(void)
{
    s_ticks++;
}

void systick_init(uint32_t cpu_hz)
{
    SysTick->LOAD = (cpu_hz / 1000UL) - 1UL;   /* 1ms */
    SysTick->VAL  = 0UL;                       /* 写任意值即清零当前计数 */
    SysTick->CTRL = SYSTICK_CTRL_CLKSOURCE |   /* 用内核时钟，不分频 */
                    SYSTICK_CTRL_TICKINT   |   /* 计到 0 产生中断 */
                    SYSTICK_CTRL_ENABLE;
}

uint32_t millis(void)
{
    return s_ticks;
}

void delay_ms(uint32_t ms)
{
    const uint32_t start = s_ticks;

    /* 用无符号减法比较，s_ticks 回绕时结果依然正确 */
    while ((s_ticks - start) < ms) {
        __WFI();
    }
}
