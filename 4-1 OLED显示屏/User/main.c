#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"

int main(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	/* PC13 心跳，用来判断程序有没有在跑、有没有被反复复位 */
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;
	GPIO_Init(GPIOC, &GPIO_InitStructure);

	/* 模块初始化 */
	OLED_Init();		//OLED初始化

	/* 显示内容 */
	OLED_ShowChar(1, 1, 'A');				//1行1列显示字符A

	OLED_ShowString(1, 3, "Hello");			//1行3列显示字符串

	OLED_ShowNum(2, 1, 12345, 5);			//2行1列显示十进制数字12345

	OLED_ShowSignedNum(2, 7, -66, 2);		//2行7列显示有符号数字-66

	OLED_ShowHexNum(3, 1, 0xAA55, 4);		//3行1列显示十六进制数字

	OLED_ShowBinNum(4, 1, 0xAA55, 10);		//4行1列显示二进制数字（屏只有80宽，最多10位）

	while (1)
	{
		/* PC13 慢闪：300ms 亮 / 300ms 灭 */
		GPIO_ResetBits(GPIOC, GPIO_Pin_13);
		Delay_ms(300);
		GPIO_SetBits(GPIOC, GPIO_Pin_13);
		Delay_ms(300);
	}
}
