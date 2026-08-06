/**
 * @file    systick.h
 * @brief   SysTick 系统节拍：1ms 计数 + 延时
 */
#ifndef SYSTICK_H
#define SYSTICK_H

#include <stdint.h>

/**
 * @brief 把 SysTick 配成 1ms 中断
 * @param cpu_hz 当前内核频率。现在没配 PLL，传 HSI_FREQ_HZ (16MHz)；
 *               以后把时钟拉到 216MHz，这里改成 216000000 即可。
 */
void systick_init(uint32_t cpu_hz);

/** 上电以来的毫秒数（约 49.7 天回绕，做差值比较不受影响） */
uint32_t millis(void);

/** 阻塞延时，内部用 WFI 等中断，比空转省电 */
void delay_ms(uint32_t ms);

#endif /* SYSTICK_H */
