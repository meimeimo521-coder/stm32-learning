#include "stm32f10x.h"
#include "Delay.h"
#include "OLED_Font.h"

/* ==================== 硬件连接 ====================
   全部挨着接在板子同一排，顺序就是 GND、3.3V、后面 6 个 IO：
   OLED 引脚        蓝板
   GND      ->      GND     （印着 G 的那根）
   VCC      ->      3.3V    （印着 3.3 的那根，千万别接 5V）
   SCL      ->      PB11
   SDA      ->      PB10
   RES      ->      PB1
   DC       ->      PB0
   CS       ->      PA7
   BLK      ->      PA6     （背光；如果偏暗就直接接 3.3V）

   屏幕：ST7735S，128x160，4 线 SPI
   对外接口和课程 4-1 的 OLED 完全一致，
   所以 OLED_ShowString(1, 1, "Hello") 这类代码一个字都不用改
   ==================================================== */

#define OLED_SCL_Set()  (GPIOB->BSRR = GPIO_Pin_11)
#define OLED_SCL_Clr()  (GPIOB->BRR  = GPIO_Pin_11)
#define OLED_SDA_Set()  (GPIOB->BSRR = GPIO_Pin_10)
#define OLED_SDA_Clr()  (GPIOB->BRR  = GPIO_Pin_10)
#define OLED_RES_Set()  (GPIOB->BSRR = GPIO_Pin_1)
#define OLED_RES_Clr()  (GPIOB->BRR  = GPIO_Pin_1)
#define OLED_DC_Set()   (GPIOB->BSRR = GPIO_Pin_0)
#define OLED_DC_Clr()   (GPIOB->BRR  = GPIO_Pin_0)
#define OLED_CS_Set()   (GPIOA->BSRR = GPIO_Pin_7)
#define OLED_CS_Clr()   (GPIOA->BRR  = GPIO_Pin_7)
#define OLED_BLK_Set()  (GPIOA->BSRR = GPIO_Pin_6)
#define OLED_BLK_Clr()  (GPIOA->BRR  = GPIO_Pin_6)

/* 屏幕尺寸：你这块是 0.96 寸，80x160 */
#define TFT_W 80
#define TFT_H 160

/* 文字颜色，RGB565 白色 */
#define OLED_COLOR_H 0xFF
#define OLED_COLOR_L 0xFF

static uint16_t OLED_CursorX;      /* 当前列 */
static uint16_t OLED_CursorY;      /* 当前行的像素纵坐标 */

/**
  * @brief  软件 SPI 发送一个字节（高位先发，上升沿采样）
  */
static void OLED_SPI_SendByte(uint8_t Byte)
{
	uint8_t i;
	for (i = 0; i < 8; i++)
	{
		OLED_SCL_Clr();
		if (Byte & 0x80) { OLED_SDA_Set(); }
		else             { OLED_SDA_Clr(); }
		Byte <<= 1;
		OLED_SCL_Set();
	}
}

/**
  * @brief  写命令（DC = 0）
  */
static void OLED_WriteCommand(uint8_t Command)
{
	OLED_CS_Clr();
	OLED_DC_Clr();
	OLED_SPI_SendByte(Command);
	OLED_CS_Set();
}

/**
  * @brief  写数据（DC = 1）
  */
static void OLED_WriteDataByte(uint8_t Data)
{
	OLED_CS_Clr();
	OLED_DC_Set();
	OLED_SPI_SendByte(Data);
	OLED_CS_Set();
}

/**
  * @brief  设置显示窗口，之后的像素数据按窗口顺序填充
  */
static void OLED_SetWindow(uint16_t X0, uint16_t Y0, uint16_t X1, uint16_t Y1)
{
	OLED_WriteCommand(0x2A);                       /* 列地址 */
	OLED_WriteDataByte(X0 >> 8); OLED_WriteDataByte(X0 & 0xFF);
	OLED_WriteDataByte(X1 >> 8); OLED_WriteDataByte(X1 & 0xFF);

	OLED_WriteCommand(0x2B);                       /* 行地址 */
	OLED_WriteDataByte(Y0 >> 8); OLED_WriteDataByte(Y0 & 0xFF);
	OLED_WriteDataByte(Y1 >> 8); OLED_WriteDataByte(Y1 & 0xFF);

	OLED_WriteCommand(0x2C);                       /* 开始写显存 */
}

/**
  * @brief  引脚初始化
  */
static void OLED_GPIO_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB, ENABLE);

	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

	/* PB11(SCL) PB10(SDA) PB1(RES) PB0(DC) */
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11 | GPIO_Pin_10 | GPIO_Pin_1 | GPIO_Pin_0;
	GPIO_Init(GPIOB, &GPIO_InitStructure);

	/* PA7(CS) PA6(BLK) */
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7 | GPIO_Pin_6;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	OLED_CS_Set();
	OLED_DC_Set();
	OLED_SCL_Set();
	OLED_SDA_Set();
	OLED_BLK_Set();                                 /* 打开背光 */
}

/**
  * @brief  ST7735 初始化
  */
static void OLED_InitSequence(void)
{
	OLED_RES_Clr();
	Delay_ms(20);
	OLED_RES_Set();
	Delay_ms(20);

	OLED_WriteCommand(0x01);                        /* 软复位 */
	Delay_ms(120);

	OLED_WriteCommand(0x11);                        /* 退出睡眠 */
	Delay_ms(120);

	OLED_WriteCommand(0xB1);                        /* 帧率 */
	OLED_WriteDataByte(0x01); OLED_WriteDataByte(0x2C); OLED_WriteDataByte(0x2D);

	OLED_WriteCommand(0xB2);
	OLED_WriteDataByte(0x01); OLED_WriteDataByte(0x2C); OLED_WriteDataByte(0x2D);

	OLED_WriteCommand(0xB3);
	OLED_WriteDataByte(0x01); OLED_WriteDataByte(0x2C); OLED_WriteDataByte(0x2D);
	OLED_WriteDataByte(0x01); OLED_WriteDataByte(0x2C); OLED_WriteDataByte(0x2D);

	OLED_WriteCommand(0xB4);                        /* 列反转 */
	OLED_WriteDataByte(0x07);

	OLED_WriteCommand(0xC0);                        /* 电源控制 */
	OLED_WriteDataByte(0xA2); OLED_WriteDataByte(0x02); OLED_WriteDataByte(0x84);

	OLED_WriteCommand(0xC1);
	OLED_WriteDataByte(0xC5);

	OLED_WriteCommand(0xC2);
	OLED_WriteDataByte(0x0A); OLED_WriteDataByte(0x00);

	OLED_WriteCommand(0xC3);
	OLED_WriteDataByte(0x8A); OLED_WriteDataByte(0x2A);

	OLED_WriteCommand(0xC4);
	OLED_WriteDataByte(0x8A); OLED_WriteDataByte(0xEE);

	OLED_WriteCommand(0xC5);                        /* VCOM */
	OLED_WriteDataByte(0x0E);

	OLED_WriteCommand(0x20);                        /* 关闭反显 */

	OLED_WriteCommand(0x36);                        /* 扫描方向 */
	OLED_WriteDataByte(0xC8);

	OLED_WriteCommand(0x3A);                        /* 16 位色 */
	OLED_WriteDataByte(0x05);

	OLED_WriteCommand(0x2A);                        /* 全屏窗口 0~79 列 */
	OLED_WriteDataByte(0x00); OLED_WriteDataByte(0x00);
	OLED_WriteDataByte(0x00); OLED_WriteDataByte(0x4F);

	OLED_WriteCommand(0x2B);                        /* 0~159 行 */
	OLED_WriteDataByte(0x00); OLED_WriteDataByte(0x00);
	OLED_WriteDataByte(0x00); OLED_WriteDataByte(0x9F);

	OLED_WriteCommand(0xE0);                        /* 正极性伽马 */
	OLED_WriteDataByte(0x02); OLED_WriteDataByte(0x1C); OLED_WriteDataByte(0x07);
	OLED_WriteDataByte(0x12); OLED_WriteDataByte(0x37); OLED_WriteDataByte(0x32);
	OLED_WriteDataByte(0x29); OLED_WriteDataByte(0x2D); OLED_WriteDataByte(0x29);
	OLED_WriteDataByte(0x25); OLED_WriteDataByte(0x2B); OLED_WriteDataByte(0x39);
	OLED_WriteDataByte(0x00); OLED_WriteDataByte(0x01); OLED_WriteDataByte(0x03);
	OLED_WriteDataByte(0x10);

	OLED_WriteCommand(0xE1);                        /* 负极性伽马 */
	OLED_WriteDataByte(0x03); OLED_WriteDataByte(0x1D); OLED_WriteDataByte(0x07);
	OLED_WriteDataByte(0x06); OLED_WriteDataByte(0x2E); OLED_WriteDataByte(0x2C);
	OLED_WriteDataByte(0x29); OLED_WriteDataByte(0x2D); OLED_WriteDataByte(0x2E);
	OLED_WriteDataByte(0x2E); OLED_WriteDataByte(0x37); OLED_WriteDataByte(0x3F);
	OLED_WriteDataByte(0x00); OLED_WriteDataByte(0x00); OLED_WriteDataByte(0x02);
	OLED_WriteDataByte(0x10);

	OLED_WriteCommand(0x13);                        /* 打开正常显示 */
	Delay_ms(10);
	OLED_WriteCommand(0x29);                        /* 打开显示 */
	Delay_ms(100);
}

/**
  * @brief  OLED设置光标位置，和课程用法一样：Y 是行(0~7)，X 是列(0~127)
  */
void OLED_SetCursor(uint8_t Y, uint8_t X)
{
	OLED_CursorY = (uint16_t)Y * 8;
	OLED_CursorX = X;
}

/**
  * @brief  写一个字节的数据
  *         对应屏幕上 1 列 x 8 个像素（bit0 在最上面），和 OLED 的页结构一致
  */
void OLED_WriteData(uint8_t Data)
{
	uint8_t i;

	if (OLED_CursorX >= TFT_W) { OLED_CursorX = 0; }

	OLED_SetWindow(OLED_CursorX, OLED_CursorY, OLED_CursorX, OLED_CursorY + 7);

	OLED_CS_Clr();
	OLED_DC_Set();
	for (i = 0; i < 8; i++)
	{
		if (Data & (1 << i))
		{
			OLED_SPI_SendByte(OLED_COLOR_H);
			OLED_SPI_SendByte(OLED_COLOR_L);
		}
		else
		{
			OLED_SPI_SendByte(0x00);
			OLED_SPI_SendByte(0x00);
		}
	}
	OLED_CS_Set();

	OLED_CursorX++;
}

/**
  * @brief  OLED清屏（整屏填黑）
  */
void OLED_Clear(void)
{
	uint32_t i;

	OLED_SetWindow(0, 0, TFT_W - 1, TFT_H - 1);

	OLED_CS_Clr();
	OLED_DC_Set();
	for (i = 0; i < (uint32_t)TFT_W * TFT_H; i++)
	{
		OLED_SPI_SendByte(0x00);
		OLED_SPI_SendByte(0x00);
	}
	OLED_CS_Set();
}

/**
  * @brief  OLED显示一个字符
  * @param  Line 行位置，范围：1~4
  * @param  Column 列位置，范围：1~16
  * @param  Char 要显示的一个字符，范围：ASCII可见字符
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
  * @brief  OLED显示字符串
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
  * @brief  OLED次方函数
  */
uint32_t OLED_Pow(uint32_t X, uint32_t Y)
{
	uint32_t Result = 1;
	while (Y--)
	{
		Result *= X;
	}
	return Result;
}

/**
  * @brief  OLED显示数字（十进制，正数）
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
  * @brief  OLED显示数字（十进制，带符号数）
  */
void OLED_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length)
{
	uint8_t i;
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
  * @brief  OLED显示数字（十六进制，正数）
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
  * @brief  OLED显示数字（二进制，正数）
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
  * @brief  OLED初始化
  */
void OLED_Init(void)
{
	Delay_ms(100);              /* 上电等待屏幕稳定 */

	OLED_GPIO_Init();           /* 引脚初始化 */
	OLED_InitSequence();        /* 屏幕初始化 */

	OLED_Clear();               /* 清屏 */
}
