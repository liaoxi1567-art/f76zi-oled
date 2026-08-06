#include "bsp_led.h"
#include "gpio.h"

/** 板级引脚表：以后加灯只改这张表，不动函数逻辑 */
typedef struct {
    GPIO_TypeDef *port;
    uint8_t       pin;
} led_pin_t;

static const led_pin_t s_leds[LED_COUNT] = {
    [LED_GREEN] = { GPIOB, 0u  },
    [LED_BLUE]  = { GPIOB, 7u  },
    [LED_RED]   = { GPIOB, 14u },
};

void led_init(void)
{
    static const gpio_cfg_t cfg = {
        .mode  = GPIO_MODE_OUTPUT,
        .otype = GPIO_OTYPE_PP,
        .speed = GPIO_SPEED_LOW,   /* 点个灯而已，低速就够，翻转沿慢一点还少点 EMI */
        .pull  = GPIO_PULL_NONE,
        .af    = 0u,
    };

    for (uint32_t i = 0; i < (uint32_t)LED_COUNT; i++) {
        gpio_config(s_leds[i].port, s_leds[i].pin, &cfg);
        gpio_clear(s_leds[i].port, s_leds[i].pin);
    }
}

void led_on(led_t led)
{
    if (led < LED_COUNT) {
        gpio_set(s_leds[led].port, s_leds[led].pin);
    }
}

void led_off(led_t led)
{
    if (led < LED_COUNT) {
        gpio_clear(s_leds[led].port, s_leds[led].pin);
    }
}

void led_toggle(led_t led)
{
    if (led < LED_COUNT) {
        gpio_toggle(s_leds[led].port, s_leds[led].pin);
    }
}

void led_write(led_t led, bool on)
{
    if (led < LED_COUNT) {
        gpio_write(s_leds[led].port, s_leds[led].pin, on);
    }
}

void led_all(bool on)
{
    for (uint32_t i = 0; i < (uint32_t)LED_COUNT; i++) {
        gpio_write(s_leds[i].port, s_leds[i].pin, on);
    }
}
