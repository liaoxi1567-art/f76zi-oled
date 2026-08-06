#include "bsp_button.h"
#include "gpio.h"
#include "systick.h"

#define BTN_PORT        GPIOC
#define BTN_PIN         13u
#define DEBOUNCE_MS     20u

void button_init(void)
{
    static const gpio_cfg_t cfg = {
        .mode  = GPIO_MODE_INPUT,
        .otype = GPIO_OTYPE_PP,       /* 输入模式下无意义，填个默认值 */
        .speed = GPIO_SPEED_LOW,
        .pull  = GPIO_PULL_NONE,      /* 板上已有下拉电阻，片内不用再拉 */
        .af    = 0u,
    };

    gpio_config(BTN_PORT, BTN_PIN, &cfg);
}

bool button_is_pressed(void)
{
    return gpio_read(BTN_PORT, BTN_PIN);
}

bool button_was_clicked(void)
{
    static bool     stable_state = false;   /* 已确认的稳定电平 */
    static bool     last_sample  = false;   /* 上次采样值 */
    static uint32_t last_change  = 0u;      /* 上次电平变化的时刻 */

    const bool     now = button_is_pressed();
    const uint32_t t   = millis();

    if (now != last_sample) {
        /* 电平刚变，重新开始计时，抖动期间不认账 */
        last_sample = now;
        last_change = t;
        return false;
    }

    if ((now != stable_state) && ((t - last_change) >= DEBOUNCE_MS)) {
        /* 保持同一电平超过消抖时间，认定为一次真实变化 */
        stable_state = now;
        return now;   /* 只在"按下"这个边沿返回 true */
    }

    return false;
}
