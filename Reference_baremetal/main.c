/**
 * @file    main.c
 * @brief   NUCLEO-F767ZI 点灯示例 —— 只放业务逻辑
 *
 * 平时跑三色跑马灯，按一下蓝色 USER 按键切换到"全亮呼吸式闪烁"，再按一下切回来。
 */
#include "bsp_led.h"
#include "bsp_button.h"
#include "systick.h"
#include "stm32f767.h"

/** 跑马灯顺序 */
static const led_t k_sequence[] = { LED_GREEN, LED_BLUE, LED_RED };
#define SEQ_LEN   (sizeof(k_sequence) / sizeof(k_sequence[0]))

#define STEP_MS   200u

typedef enum {
    MODE_CHASE = 0,   /*!< 跑马灯 */
    MODE_BLINK,       /*!< 三灯齐闪 */
} mode_t;

static void run_chase(uint32_t step)
{
    led_all(false);
    led_on(k_sequence[step % SEQ_LEN]);
}

static void run_blink(uint32_t step)
{
    led_all((step % 2u) == 0u);
}

int main(void)
{
    systick_init(HSI_FREQ_HZ);   /* 现在跑 HSI 16MHz，配好 PLL 后改成 216000000 */
    led_init();
    button_init();

    mode_t   mode      = MODE_CHASE;
    uint32_t step      = 0u;
    uint32_t next_step = millis();

    for (;;) {
        /* 按键要高频轮询才能消抖，所以不能用 delay_ms 卡住主循环 */
        if (button_was_clicked()) {
            mode = (mode == MODE_CHASE) ? MODE_BLINK : MODE_CHASE;
            step = 0u;
            led_all(false);
        }

        /* 非阻塞节拍：时间到了才走下一步 */
        if ((millis() - next_step) < 0x80000000u) {
            next_step += STEP_MS;

            if (mode == MODE_CHASE) {
                run_chase(step);
            } else {
                run_blink(step);
            }
            step++;
        }

        /* SysTick 每 1ms 会把 CPU 唤醒，等于按 1ms 的节奏轮询按键，比死循环省电 */
        __WFI();
    }
}
