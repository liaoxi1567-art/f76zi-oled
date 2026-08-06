#include "Sysclock.h"
#include "LED.h"

/**
  * 函    数：系统初始化（上电后第一个调用，其他模块都依赖它）
  * 参    数：无
  * 返 回 值：无
  * 说    明：依次做四件事 —— 开Cache、启HAL、把主频拉到216MHz、开调试支持。
  *          F103用SPL时这些由SystemInit代劳，F7用HAL必须自己写。
  */
void Sysclock_Init(void)
{
	RCC_OscInitTypeDef OSC_InitStruct = {0};
	RCC_ClkInitTypeDef CLK_InitStruct = {0};

	/* 1. 开L1 Cache（F7特有，F1/F4没有）
	 *    指令Cache随便开；数据Cache开了以后，将来用DMA时收发缓冲区
	 *    必须做Cache维护，否则数据对不上 */
	SCB_EnableICache();
	SCB_EnableDCache();

	/* 2. 启动HAL：装Flash预取/ART、配NVIC分组、SysTick起1ms节拍 */
	HAL_Init();

	/* 3. 电压调节器切到Scale1档，不切上不了216MHz */
	__HAL_RCC_PWR_CLK_ENABLE();
	__HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

	/* 4. HSI 16MHz 经PLL倍频到216MHz
	 *    VCO输入 = 16MHz / PLLM(8)   = 2MHz    要求1~2MHz
	 *    VCO输出 = 2MHz  * PLLN(216) = 432MHz  要求100~432MHz
	 *    SYSCLK  = 432MHz / PLLP(2)  = 216MHz  F767上限
	 *    PLLQ给USB/SDMMC用：432MHz / 9 = 48MHz
	 *
	 *    这里不用HSE：板上X3晶振空贴，8MHz来自ST-LINK的MCO，
	 *    而这块板的ST-LINK已被刷成J-Link OB，MCO在不在没保证 */
	OSC_InitStruct.OscillatorType      = RCC_OSCILLATORTYPE_HSI;
	OSC_InitStruct.HSIState            = RCC_HSI_ON;
	OSC_InitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
	OSC_InitStruct.PLL.PLLState        = RCC_PLL_ON;
	OSC_InitStruct.PLL.PLLSource       = RCC_PLLSOURCE_HSI;
	OSC_InitStruct.PLL.PLLM            = 8;
	OSC_InitStruct.PLL.PLLN            = 216;
	OSC_InitStruct.PLL.PLLP            = RCC_PLLP_DIV2;
	OSC_InitStruct.PLL.PLLQ            = 9;
#if defined(RCC_PLLCFGR_PLLR)
	OSC_InitStruct.PLL.PLLR            = 2;
#endif
	if (HAL_RCC_OscConfig(&OSC_InitStruct) != HAL_OK)
	{
		Error_Handler();
	}

	/* 5. 使能Over-drive —— F7独有，超过180MHz必须开，F4没这一步 */
	if (HAL_PWREx_EnableOverDrive() != HAL_OK)
	{
		Error_Handler();
	}

	/* 6. 切到PLL并分频
	 *    HCLK  = 216MHz
	 *    PCLK1 = 216/4 = 54MHz   APB1上限54MHz
	 *    PCLK2 = 216/2 = 108MHz  APB2上限108MHz
	 *    216MHz@3.3V 需要7个Flash等待周期，给少了直接死机 */
	CLK_InitStruct.ClockType      = RCC_CLOCKTYPE_HCLK  | RCC_CLOCKTYPE_SYSCLK |
	                                RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
	CLK_InitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
	CLK_InitStruct.AHBCLKDivider  = RCC_SYSCLK_DIV1;
	CLK_InitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
	CLK_InitStruct.APB2CLKDivider = RCC_HCLK_DIV2;
	if (HAL_RCC_ClockConfig(&CLK_InitStruct, FLASH_LATENCY_7) != HAL_OK)
	{
		Error_Handler();
	}

	/* 7. 打开DWT周期计数器，供Delay_us()使用
	 *    注意：Cortex-M7的DWT有软件锁，要先写魔数解锁，M3/M4没这一步。
	 *    漏了的表现是CYCCNT一直读0，Delay_us()完全不生效 */
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	DWT->LAR    = 0xC5ACCE55U;
	DWT->CYCCNT = 0;
	DWT->CTRL  |= DWT_CTRL_CYCCNTENA_Msk;

	/* 8. 允许核进入睡眠后调试器仍能访问，方便打断点 */
	HAL_DBGMCU_EnableDBGSleepMode();
}

/**
  * 函    数：出错处理
  * 参    数：无
  * 返 回 值：无
  * 说    明：关中断+红灯常亮+死循环。调试时PC停在这里就说明初始化失败了
  */
void Error_Handler(void)
{
	__disable_irq();
	LED_Init();
	LED_On(LED3);
	while (1);
}

#ifdef USE_FULL_ASSERT
/**
  * 函    数：HAL参数断言失败的落脚点
  * 参    数：file 出错的文件名，line 出错的行号
  * 返 回 值：无
  * 说    明：在这里打个断点，就能看到是哪一行给HAL传了非法参数
  */
void assert_failed(uint8_t *file, uint32_t line)
{
	(void)file;
	(void)line;
	Error_Handler();
}
#endif
