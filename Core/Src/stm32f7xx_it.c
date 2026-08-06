#include "stm32f7xx_hal.h"
#include "stm32f7xx_it.h"

/* 这些函数名必须和 startup_stm32f767xx.s 里向量表用的名字一致，
   定义了就自动覆盖启动文件里那个weak的Default_Handler */

void NMI_Handler(void)
{
	while (1);
}

/**
  * 说    明：调试时PC停在这里，看 SCB->CFSR / HFSR / BFAR 就能定位故障原因，
  *          调用栈往上翻能找到出事的那行代码
  */
void HardFault_Handler(void)
{
	while (1);
}

void MemManage_Handler(void)
{
	while (1);
}

void BusFault_Handler(void)
{
	while (1);
}

void UsageFault_Handler(void)
{
	while (1);
}

void SVC_Handler(void)
{
}

void DebugMon_Handler(void)
{
}

void PendSV_Handler(void)
{
}

/**
  * 说    明：HAL的1ms时基，HAL_GetTick() / HAL_Delay() 都靠它
  */
void SysTick_Handler(void)
{
	HAL_IncTick();
}
