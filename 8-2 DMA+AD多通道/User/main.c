#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "AD.h"

volatile float AD_Voltage[4] = {0};		//定义用于存放各通道电压值的全局数组

int main(void)
{
	uint8_t i;
	
	/*模块初始化*/
	AD_Init();					//AD初始化
	
	while (1)
	{
		for (i = 0; i < 4; i ++)
		{
			AD_Voltage[i] = (float)AD_Value[i] / 4095.0f * 3.3f;	//将AD值换算为电压值(0~3.3V)
		}
		
		Delay_ms(100);			//延时100ms，手动增加一些转换的间隔时间
	}
}
