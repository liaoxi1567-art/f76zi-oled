#include "Delay.h"
#include "stm32f7xx_hal.h"

/* 计数器由 Sysclock_Init() 打开，本模块不需要单独初始化 */

/**
  * 函    数：微秒级延时
  * 参    数：us 延时时长，范围 0~19秒（受DWT 32位计数器回绕限制）
  * 返 回 值：无
  * 说    明：用内核DWT周期计数器计时，不占用任何定时器外设，精度到时钟周期
  */
void Delay_us(uint32_t us)
{
	uint32_t Start  = DWT->CYCCNT;
	uint32_t Cycles = us * (SystemCoreClock / 1000000U);

	/* 无符号减法，CYCCNT溢出回绕时结果依然正确 */
	while (DWT->CYCCNT - Start < Cycles);
}

/**
  * 函    数：毫秒级延时
  * 参    数：ms 延时时长
  * 返 回 值：无
  */
void Delay_ms(uint32_t ms)
{
	HAL_Delay(ms);
}

/**
  * 函    数：秒级延时
  * 参    数：s 延时时长
  * 返 回 值：无
  */
void Delay_s(uint32_t s)
{
	HAL_Delay(s * 1000U);
}
