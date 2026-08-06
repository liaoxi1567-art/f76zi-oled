#ifndef __OLED_H
#define __OLED_H

#include <stdint.h>

/* SSD1306 128x64 OLED，软件模拟I2C驱动
 *
 * 四针模块直插CN7，不用跳线。模块针序 GND/VDD/SCK/SDA 正好对应
 * CN7外侧列**从下往上**连续四孔（全板唯一一处这样的位置）：
 *     CN7 脚8 = GND
 *     CN7 脚6 = AREF (3.3V)  <- VDD
 *     CN7 脚4 = PB9  (D14)   <- SCK
 *     CN7 脚2 = PB8  (D15)   <- SDA
 * 插的时候GND那端朝板子下方（靠CN10一侧）。
 *
 * 注意：为迁就模块针序，SCL/SDA与板上丝印是反的（丝印D15=SCL、D14=SDA）。
 *      软件模拟I2C不挑引脚，改宏即可，别看着别扭又改回去。
 */

void OLED_Init(void);
void OLED_Clear(void);
void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char);
void OLED_ShowString(uint8_t Line, uint8_t Column, char *String);
void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);
void OLED_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length);
void OLED_ShowHexNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);
void OLED_ShowBinNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);

uint8_t OLED_IsConnected(void);

/* I2C半周期延时(us)，运行时可改。值越大总线越慢越稳。
   2≈250kHz  4≈125kHz  8≈62kHz  16≈31kHz */
extern uint32_t OLED_HalfPeriodUs;

#endif
