#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "MyDMA.h"

volatile uint8_t DataA[] = {0x01, 0x02, 0x03, 0x04};	//定义测试数组DataA，为数据源
volatile uint8_t DataB[] = {0, 0, 0, 0};				//定义测试数组DataB，为数据目的地
volatile uint32_t TransferCount = 0;					//定义DMA转运计数变量

int main(void)
{
	/*模块初始化*/
	MyDMA_Init((uint32_t)DataA, (uint32_t)DataB, 4);	//DMA初始化，把源数组和目的数组的地址传入
	
	while (1)
	{
		DataA[0] ++;		//变换测试数据
		DataA[1] ++;
		DataA[2] ++;
		DataA[3] ++;
		
		Delay_ms(1000);		//延时1s，观察转运前的现象
		
		MyDMA_Transfer();	//使用DMA转运数组，从DataA转运到DataB
		TransferCount ++;	//每完成一次DMA转运，计数自增1
		
		Delay_ms(1000);		//延时1s，观察转运后的现象
	}
}
