#include "stm32f10x.h"
#include "Delay.h"
#include "PWM.h"
#include "IC.h"

uint32_t Freq;		// 必须定义在 main 外面（全局变量）

int main(void)
{
	PWM_Init();
	IC_Init();

	PWM_SetPrescaler(7200 - 1);		// 输出频率 = 72M / 720 / 100 = 1000 Hz
	PWM_SetCompare1(50);			// 占空比 50%

	while (1)
	{
		Freq = IC_GetFreq();		// 实时把测到的频率写进 Freq
	}
}