#ifndef __LED_H
#define __LED_H

#include <stdint.h>

/* 板载三个用户LED，引脚见 UM1974：全部高电平点亮 */
typedef enum
{
	LED1 = 0,		/* 绿色，PB0  */
	LED2,			/* 蓝色，PB7  */
	LED3,			/* 红色，PB14 */
	LED_NUM			/* 放最后，自动等于LED个数 */
} LED_t;

void LED_Init(void);
void LED_On(LED_t LEDx);
void LED_Off(LED_t LEDx);
void LED_Turn(LED_t LEDx);
void LED_AllOff(void);

#endif
