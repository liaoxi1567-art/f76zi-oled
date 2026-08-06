#include "stm32f7xx_hal.h"
#include "Sysclock.h"
#include "Delay.h"
#include "LED.h"
#include "Key.h"
#include "OLED.h"

/* 跑马灯顺序，改这张表就能改顺序 */
static const LED_t LED_Sequence[] = { LED1, LED2, LED3 };
#define LED_SEQ_NUM		(sizeof(LED_Sequence) / sizeof(LED_Sequence[0]))

#define STEP_MS			200U		/* 跑马灯步进间隔 */

#define MODE_CHASE		0			/* 跑马灯 */
#define MODE_BLINK		1			/* 三灯齐闪 */

/* 故意用全局非static变量：调试时直接加到VS Code监视窗口就能看屏接没接上。
   0 = 没接好（查接线/电源/上拉），1 = 屏有应答 */
uint8_t OLED_Ready;

/**
  * 函    数：非阻塞定时判断
  * 参    数：Next 下次触发的时刻，到点后自动累加
  * 参    数：Interval 触发间隔，单位ms
  * 返 回 值：到时间返回1，否则返回0
  * 说    明：用它代替Delay_ms()，主循环才不会被卡住，按键也才能及时响应。
  *          用有符号比较，HAL_GetTick()跨49.7天回绕时结果依然正确
  */
static uint8_t TimeUp(uint32_t *Next, uint32_t Interval)
{
	if ((int32_t)(HAL_GetTick() - *Next) < 0)
	{
		return 0;
	}

	*Next += Interval;
	return 1;
}

int main(void)
{
	uint8_t  Mode       = MODE_CHASE;
	uint32_t Step       = 0;
	uint32_t Second     = 0;
	uint32_t NextStep   = 0;
	uint32_t NextSecond = 0;

	Sysclock_Init();
	LED_Init();
	Key_Init();

	/* 先探测再初始化，屏没接好时跳过，省得白等一次清屏 */
	OLED_Ready = OLED_IsConnected();
	if (OLED_Ready)
	{
		OLED_Init();
		OLED_ShowString(1, 1, "F767ZI");
		OLED_ShowString(2, 1, "HAL  216MHz");
		OLED_ShowString(3, 1, "Mode:Chase");
		OLED_ShowString(4, 1, "Up:");
	}

	while (1)
	{
		/* 按键：切换显示模式 */
		if (Key_GetNum() == 1)
		{
			Mode = !Mode;
			Step = 0;
			LED_AllOff();

			if (OLED_Ready)
			{
				OLED_ShowString(3, 1, (Mode == MODE_CHASE) ? "Mode:Chase" : "Mode:Blink");
			}
		}

		/* 每200ms走一步灯 */
		if (TimeUp(&NextStep, STEP_MS))
		{
			if (Mode == MODE_CHASE)
			{
				LED_AllOff();
				LED_On(LED_Sequence[Step % LED_SEQ_NUM]);
			}
			else
			{
				LED_Turn(LED1);
				LED_Turn(LED2);
				LED_Turn(LED3);
			}

			Step++;
		}

		/* 每1s刷新一次运行秒数。
		   软件I2C是阻塞的，刷5位数字约10ms，这段时间灯是停住的 */
		if (TimeUp(&NextSecond, 1000))
		{
			Second++;

			if (OLED_Ready)
			{
				OLED_ShowNum(4, 4, Second, 5);
			}
		}
	}
}
