#include "Key.h"
#include "stm32f7xx_hal.h"

/* 板载蓝色用户按键B1，见 UM1974：接PC13，板上已有下拉，**按下为高电平** */
#define KEY_PORT		GPIOC
#define KEY_PIN			GPIO_PIN_13
#define KEY_DEBOUNCE_MS	20U

/**
  * 函    数：按键初始化
  * 参    数：无
  * 返 回 值：无
  */
void Key_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};

	__HAL_RCC_GPIOC_CLK_ENABLE();

	GPIO_InitStruct.Pin   = KEY_PIN;
	GPIO_InitStruct.Mode  = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull  = GPIO_NOPULL;		/* 板上已有下拉，片内不用再拉 */
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

	HAL_GPIO_Init(KEY_PORT, &GPIO_InitStruct);
}

/**
  * 函    数：获取按键键码
  * 参    数：无
  * 返 回 值：1 = B1被按下（一次按下只返回一次），0 = 无动作
  * 说    明：江科大原版是阻塞式的（按下后while等松手），那样会卡住主循环里的
  *          跑马灯和OLED刷新。这里改成非阻塞状态机，需要在主循环里反复调用
  */
uint8_t Key_GetNum(void)
{
	static uint8_t  LastLevel   = 0;	/* 上次采样到的电平 */
	static uint8_t  StableLevel = 0;	/* 已确认稳定的电平 */
	static uint32_t LastTime    = 0;	/* 上次电平变化的时刻 */

	uint8_t  Level = (HAL_GPIO_ReadPin(KEY_PORT, KEY_PIN) == GPIO_PIN_SET);
	uint32_t Now   = HAL_GetTick();

	/* 电平刚变，重新计时，抖动期间不认账 */
	if (Level != LastLevel)
	{
		LastLevel = Level;
		LastTime  = Now;
		return 0;
	}

	/* 同一电平保持超过消抖时间，认定为一次真实变化 */
	if (Level != StableLevel && Now - LastTime >= KEY_DEBOUNCE_MS)
	{
		StableLevel = Level;
		if (Level)
		{
			return 1;					/* 只在“按下”这个边沿返回 */
		}
	}

	return 0;
}
