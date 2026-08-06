/**
 * @file    bsp_led.h
 * @brief   NUCLEO-F767ZI 板载 LED（板级层：知道哪个灯接在哪根引脚上）
 *
 * 引脚来自 UM1974《STM32 Nucleo-144 boards》：
 *   LD1 绿 = PB0    LD2 蓝 = PB7    LD3 红 = PB14
 * 全部高电平点亮。
 */
#ifndef BSP_LED_H
#define BSP_LED_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    LED_GREEN = 0,
    LED_BLUE,
    LED_RED,
    LED_COUNT           /*!< 放最后，自动等于 LED 个数 */
} led_t;

/** 配置三个 LED 引脚为推挽输出，并全部熄灭 */
void led_init(void);

void led_on(led_t led);
void led_off(led_t led);
void led_toggle(led_t led);
void led_write(led_t led, bool on);

/** 一次操作全部 LED */
void led_all(bool on);

#endif /* BSP_LED_H */
