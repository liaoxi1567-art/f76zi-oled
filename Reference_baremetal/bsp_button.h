/**
 * @file    bsp_button.h
 * @brief   NUCLEO-F767ZI 用户按键 B1（蓝色）
 *
 * UM1974：B1 接 PC13，板上已有下拉，**按下为高电平**（和常见的按下拉低相反）
 */
#ifndef BSP_BUTTON_H
#define BSP_BUTTON_H

#include <stdbool.h>

void button_init(void);

/** 当前电平，未消抖 */
bool button_is_pressed(void);

/**
 * @brief 消抖后的"按下瞬间"检测，一次按键只返回一次 true
 * @note  需要在主循环里反复调用；依赖 systick 的 millis()
 */
bool button_was_clicked(void);

#endif /* BSP_BUTTON_H */
