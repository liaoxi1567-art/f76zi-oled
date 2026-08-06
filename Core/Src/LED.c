#include "LED.h"
#include "stm32f7xx_hal.h"

/* 引脚表：以后加灯只改这张表，下面的函数一行都不用动 */
static const struct
{
	GPIO_TypeDef *Port;
	uint16_t      Pin;
} LED_Map[LED_NUM] =
{
	[LED1] = { GPIOB, GPIO_PIN_0  },
	[LED2] = { GPIOB, GPIO_PIN_7  },
	[LED3] = { GPIOB, GPIO_PIN_14 },
};

/**
  * 函    数：LED初始化
  * 参    数：无
  * 返 回 值：无
  */
void LED_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	uint8_t i;

	/* F7的GPIO挂在AHB1，不是F103的APB2 */
	__HAL_RCC_GPIOB_CLK_ENABLE();

	GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull  = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

	for (i = 0; i < LED_NUM; i++)
	{
		GPIO_InitStruct.Pin = LED_Map[i].Pin;
		HAL_GPIO_Init(LED_Map[i].Port, &GPIO_InitStruct);
	}

	LED_AllOff();
}

/**
  * 函    数：点亮指定LED
  * 参    数：LEDx 取值 LED1 / LED2 / LED3
  * 返 回 值：无
  */
void LED_On(LED_t LEDx)
{
	if (LEDx < LED_NUM)
	{
		HAL_GPIO_WritePin(LED_Map[LEDx].Port, LED_Map[LEDx].Pin, GPIO_PIN_SET);
	}
}

/**
  * 函    数：熄灭指定LED
  * 参    数：LEDx 取值 LED1 / LED2 / LED3
  * 返 回 值：无
  */
void LED_Off(LED_t LEDx)
{
	if (LEDx < LED_NUM)
	{
		HAL_GPIO_WritePin(LED_Map[LEDx].Port, LED_Map[LEDx].Pin, GPIO_PIN_RESET);
	}
}

/**
  * 函    数：翻转指定LED
  * 参    数：LEDx 取值 LED1 / LED2 / LED3
  * 返 回 值：无
  */
void LED_Turn(LED_t LEDx)
{
	if (LEDx < LED_NUM)
	{
		HAL_GPIO_TogglePin(LED_Map[LEDx].Port, LED_Map[LEDx].Pin);
	}
}

/**
  * 函    数：熄灭全部LED
  * 参    数：无
  * 返 回 值：无
  */
void LED_AllOff(void)
{
	uint8_t i;

	for (i = 0; i < LED_NUM; i++)
	{
		LED_Off((LED_t)i);
	}
}
