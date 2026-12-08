#include "stm32f10x.h"

int main(void)
{
	GPIO_InitTypeDef s;

	s.GPIO_Mode  = GPIO_Mode_Out_PP;
	s.GPIO_Speed = GPIO_Speed_50MHz;
	s.GPIO_Pin   = GPIO_Pin_12;

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
	GPIO_Init(GPIOB, &s);

	GPIO_SetBits(GPIOB, GPIO_Pin_12);

	while (1);
}