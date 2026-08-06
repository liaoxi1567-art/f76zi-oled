#include "OLED.h"
#include "OLED_Font.h"
#include "Delay.h"
#include "stm32f7xx_hal.h"

/*============================ 硬件配置 ============================*/

#define OLED_PORT			GPIOB
#define OLED_SCL_PIN		GPIO_PIN_9		/* CN7 脚4 */
#define OLED_SDA_PIN		GPIO_PIN_8		/* CN7 脚2 */
#define OLED_ADDRESS		0x78			/* SSD1306写地址，7位地址0x3C左移1位 */

/* 半个时钟周期的延时，单位us
 *   2 -> SCL约250kHz（标准模式，最稳）
 *   1 -> 约400kHz（快速模式上限）
 * 屏花或不亮时先把这个值调大试试。
 *
 * 江科大原版这里没有任何延时，靠F103@72MHz下HAL_GPIO_WritePin的执行时间
 * 凑“天然延时”。F767跑216MHz还开了I-Cache和ART，同样的代码SCL会快好几倍，
 * 直接冲出SSD1306的时序范围 —— 这是移植时必须补的一处。 */
#define OLED_HALF_PERIOD_US	2U

/* 改成运行时可调，方便现场二分找临界点。默认值就是上面那个宏 */
uint32_t OLED_HalfPeriodUs = OLED_HALF_PERIOD_US;

/*========================== I2C底层（软件模拟） ==========================*/

#define OLED_W_SCL(x)	HAL_GPIO_WritePin(OLED_PORT, OLED_SCL_PIN, (x) ? GPIO_PIN_SET : GPIO_PIN_RESET)
#define OLED_W_SDA(x)	HAL_GPIO_WritePin(OLED_PORT, OLED_SDA_PIN, (x) ? GPIO_PIN_SET : GPIO_PIN_RESET)
#define OLED_R_SCL()	(HAL_GPIO_ReadPin(OLED_PORT, OLED_SCL_PIN) == GPIO_PIN_SET)
#define OLED_R_SDA()	(HAL_GPIO_ReadPin(OLED_PORT, OLED_SDA_PIN) == GPIO_PIN_SET)

static uint8_t OLED_LastAck;			/* 最近一次发送收到的应答，1=从机拉低了SDA */

/**
  * 函    数：I2C引脚初始化
  * 参    数：无
  * 返 回 值：无
  */
static void OLED_I2C_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};

	__HAL_RCC_GPIOB_CLK_ENABLE();

	GPIO_InitStruct.Pin   = OLED_SCL_PIN | OLED_SDA_PIN;
	GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_OD;	/* 开漏：写1只是松手，靠上拉拉高 */
	GPIO_InitStruct.Pull  = GPIO_NOPULL;			/* 依赖模块板载的4.7k上拉 */
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

	HAL_GPIO_Init(OLED_PORT, &GPIO_InitStruct);

	OLED_W_SCL(1);
	OLED_W_SDA(1);
	Delay_us(OLED_HalfPeriodUs);
}

/**
  * 函    数：I2C起始
  * 参    数：无
  * 返 回 值：无
  */
static void OLED_I2C_Start(void)
{
	OLED_W_SDA(1);
	OLED_W_SCL(1);
	Delay_us(OLED_HalfPeriodUs);
	OLED_W_SDA(0);						/* SCL高时SDA下降沿 = 起始条件 */
	Delay_us(OLED_HalfPeriodUs);
	OLED_W_SCL(0);
	Delay_us(OLED_HalfPeriodUs);
}

/**
  * 函    数：I2C停止
  * 参    数：无
  * 返 回 值：无
  */
static void OLED_I2C_Stop(void)
{
	OLED_W_SDA(0);
	OLED_W_SCL(1);
	Delay_us(OLED_HalfPeriodUs);
	OLED_W_SDA(1);						/* SCL高时SDA上升沿 = 停止条件 */

	/* t_BUF：STOP到下一个START之间的总线空闲时间，I2C标准模式要求>=4.7us。
	   江科大原版和我之前的版本都只留了半个周期，属于踩线 */
	Delay_us(OLED_HalfPeriodUs * 3U);
}

/**
  * 函    数：I2C发送一个字节
  * 参    数：Byte 要发送的字节
  * 返 回 值：无
  * 说    明：第9拍的应答位会读回来存进OLED_LastAck，供OLED_IsConnected()排查用
  */
static void OLED_I2C_SendByte(uint8_t Byte)
{
	uint8_t i;

	for (i = 0; i < 8; i++)
	{
		OLED_W_SDA(!!(Byte & (0x80 >> i)));
		Delay_us(OLED_HalfPeriodUs);
		OLED_W_SCL(1);
		Delay_us(OLED_HalfPeriodUs);
		OLED_W_SCL(0);
	}

	OLED_W_SDA(1);						/* 松开SDA，让从机决定电平 */
	Delay_us(OLED_HalfPeriodUs);
	OLED_W_SCL(1);
	Delay_us(OLED_HalfPeriodUs);
	OLED_LastAck = !OLED_R_SDA();		/* 从机拉低 = ACK */
	OLED_W_SCL(0);
	Delay_us(OLED_HalfPeriodUs);
}

/**
  * 函    数：OLED写命令
  * 参    数：Command 要写入的命令
  * 返 回 值：无
  */
static void OLED_WriteCommand(uint8_t Command)
{
	OLED_I2C_Start();
	OLED_I2C_SendByte(OLED_ADDRESS);
	OLED_I2C_SendByte(0x00);			/* 写命令 */
	OLED_I2C_SendByte(Command);
	OLED_I2C_Stop();
}

/**
  * 函    数：OLED写数据
  * 参    数：Data 要写入的数据
  * 返 回 值：无
  */
static void OLED_WriteData(uint8_t Data)
{
	OLED_I2C_Start();
	OLED_I2C_SendByte(OLED_ADDRESS);
	OLED_I2C_SendByte(0x40);			/* 写数据 */
	OLED_I2C_SendByte(Data);
	OLED_I2C_Stop();
}

/**
  * 函    数：探测屏是否真的挂在总线上
  * 参    数：无
  * 返 回 值：1 = 从机回了ACK，接线和地址都对；0 = 没接好
  * 说    明：先确认松手后两根线能被上拉拉高，再寻址。
  *          少了第一步会有假阳性：没上拉时SDA悬空读回低电平，
  *          正好在第9拍被当成从机给的ACK，"明明没接屏却报连上了"
  */
uint8_t OLED_IsConnected(void)
{
	OLED_I2C_Init();					/* 自带引脚初始化，可在OLED_Init()之前单独调用 */

	OLED_W_SCL(1);
	OLED_W_SDA(1);
	Delay_us(10);

	if (!OLED_R_SCL() || !OLED_R_SDA())
	{
		return 0;						/* 松手后仍是低：没上拉/没接屏/总线被拽死 */
	}

	OLED_I2C_Start();
	OLED_I2C_SendByte(OLED_ADDRESS);
	OLED_I2C_Stop();

	return OLED_LastAck;
}

/*============================== 显示层 ==============================*/

/**
  * 函    数：OLED设置光标位置
  * 参    数：Y 以左上角为原点，向下方向的坐标，范围0~7
  * 参    数：X 以左上角为原点，向右方向的坐标，范围0~127
  * 返 回 值：无
  */
static void OLED_SetCursor(uint8_t Y, uint8_t X)
{
	OLED_WriteCommand(0xB0 | Y);
	OLED_WriteCommand(0x10 | ((X & 0xF0) >> 4));
	OLED_WriteCommand(0x00 | (X & 0x0F));
}

/**
  * 函    数：OLED次方函数
  * 参    数：X 底数，Y 指数
  * 返 回 值：X的Y次方
  */
static uint32_t OLED_Pow(uint32_t X, uint32_t Y)
{
	uint32_t Result = 1;

	while (Y--)
	{
		Result *= X;
	}

	return Result;
}

/**
  * 函    数：OLED清屏
  * 参    数：无
  * 返 回 值：无
  */
void OLED_Clear(void)
{
	uint8_t i, j;

	for (j = 0; j < 8; j++)
	{
		OLED_SetCursor(j, 0);
		for (i = 0; i < 128; i++)
		{
			OLED_WriteData(0x00);
		}
	}
}

/**
  * 函    数：OLED显示一个字符
  * 参    数：Line 行位置，范围1~4
  * 参    数：Column 列位置，范围1~16
  * 参    数：Char 要显示的一个字符，范围ASCII可见字符
  * 返 回 值：无
  */
void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char)
{
	uint8_t i;

	OLED_SetCursor((Line - 1) * 2, (Column - 1) * 8);
	for (i = 0; i < 8; i++)
	{
		OLED_WriteData(OLED_F8x16[Char - ' '][i]);
	}

	OLED_SetCursor((Line - 1) * 2 + 1, (Column - 1) * 8);
	for (i = 0; i < 8; i++)
	{
		OLED_WriteData(OLED_F8x16[Char - ' '][i + 8]);
	}
}

/**
  * 函    数：OLED显示字符串
  * 参    数：Line 起始行位置，范围1~4
  * 参    数：Column 起始列位置，范围1~16
  * 参    数：String 要显示的字符串
  * 返 回 值：无
  */
void OLED_ShowString(uint8_t Line, uint8_t Column, char *String)
{
	uint8_t i;

	for (i = 0; String[i] != '\0'; i++)
	{
		OLED_ShowChar(Line, Column + i, String[i]);
	}
}

/**
  * 函    数：OLED显示数字（十进制，正数）
  * 参    数：Line 起始行位置，范围1~4
  * 参    数：Column 起始列位置，范围1~16
  * 参    数：Number 要显示的数字，范围0~4294967295
  * 参    数：Length 要显示数字的长度，范围1~10
  * 返 回 值：无
  */
void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i;

	for (i = 0; i < Length; i++)
	{
		OLED_ShowChar(Line, Column + i, Number / OLED_Pow(10, Length - i - 1) % 10 + '0');
	}
}

/**
  * 函    数：OLED显示数字（十进制，带符号数）
  * 参    数：Line 起始行位置，范围1~4
  * 参    数：Column 起始列位置，范围1~16
  * 参    数：Number 要显示的数字，范围-2147483648~2147483647
  * 参    数：Length 要显示数字的长度，范围1~10
  * 返 回 值：无
  */
void OLED_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length)
{
	uint8_t  i;
	uint32_t Number1;

	if (Number >= 0)
	{
		OLED_ShowChar(Line, Column, '+');
		Number1 = Number;
	}
	else
	{
		OLED_ShowChar(Line, Column, '-');
		Number1 = -Number;
	}

	for (i = 0; i < Length; i++)
	{
		OLED_ShowChar(Line, Column + i + 1, Number1 / OLED_Pow(10, Length - i - 1) % 10 + '0');
	}
}

/**
  * 函    数：OLED显示数字（十六进制，正数）
  * 参    数：Line 起始行位置，范围1~4
  * 参    数：Column 起始列位置，范围1~16
  * 参    数：Number 要显示的数字，范围0~0xFFFFFFFF
  * 参    数：Length 要显示数字的长度，范围1~8
  * 返 回 值：无
  */
void OLED_ShowHexNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i, SingleNumber;

	for (i = 0; i < Length; i++)
	{
		SingleNumber = Number / OLED_Pow(16, Length - i - 1) % 16;
		if (SingleNumber < 10)
		{
			OLED_ShowChar(Line, Column + i, SingleNumber + '0');
		}
		else
		{
			OLED_ShowChar(Line, Column + i, SingleNumber - 10 + 'A');
		}
	}
}

/**
  * 函    数：OLED显示数字（二进制，正数）
  * 参    数：Line 起始行位置，范围1~4
  * 参    数：Column 起始列位置，范围1~16
  * 参    数：Number 要显示的数字，范围0~1111 1111 1111 1111
  * 参    数：Length 要显示数字的长度，范围1~16
  * 返 回 值：无
  */
void OLED_ShowBinNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i;

	for (i = 0; i < Length; i++)
	{
		OLED_ShowChar(Line, Column + i, Number / OLED_Pow(2, Length - i - 1) % 2 + '0');
	}
}

/**
  * 函    数：OLED初始化
  * 参    数：无
  * 返 回 值：无
  */
void OLED_Init(void)
{
	Delay_ms(100);						/* 上电延时。江科大原版用空for循环，
										   没加volatile会被编译器优化掉，
										   而且长度随主频变，不可靠 */
	OLED_I2C_Init();

	OLED_WriteCommand(0xAE);	/* 关闭显示 */
	OLED_WriteCommand(0xD5);	/* 设置显示时钟分频比/振荡器频率 */
	OLED_WriteCommand(0x80);
	OLED_WriteCommand(0xA8);	/* 设置多路复用率 */
	OLED_WriteCommand(0x3F);
	OLED_WriteCommand(0xD3);	/* 设置显示偏移 */
	OLED_WriteCommand(0x00);
	OLED_WriteCommand(0x40);	/* 设置显示开始行 */
	OLED_WriteCommand(0xA1);	/* 设置左右方向，0xA1正常 0xA0左右反置 */
	OLED_WriteCommand(0xC8);	/* 设置上下方向，0xC8正常 0xC0上下反置 */
	OLED_WriteCommand(0xDA);	/* 设置COM引脚硬件配置 */
	OLED_WriteCommand(0x12);
	OLED_WriteCommand(0x81);	/* 设置对比度 */
	OLED_WriteCommand(0xCF);
	OLED_WriteCommand(0xD9);	/* 设置预充电周期 */
	OLED_WriteCommand(0xF1);
	OLED_WriteCommand(0xDB);	/* 设置VCOMH取消选择级别 */
	OLED_WriteCommand(0x30);
	OLED_WriteCommand(0xA4);	/* 设置整个显示打开/关闭 */
	OLED_WriteCommand(0xA6);	/* 设置正常/反色显示 */
	OLED_WriteCommand(0x8D);	/* 设置充电泵 */
	OLED_WriteCommand(0x14);
	OLED_WriteCommand(0xAF);	/* 开启显示 */

	OLED_Clear();
}
