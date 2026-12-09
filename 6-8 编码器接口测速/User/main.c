#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "Timer.h"
#include "Encoder.h"

volatile int16_t Speed = 0;				//编码器测速结果（最近1秒内的计数增量，带正负方向）
volatile int16_t Encoder_CNT = 0;		//TIM3编码器实时计数值（未清零前的当前累积值，便于实时观察）
volatile uint32_t Timer_Tick = 0;		//TIM2定时中断计数（每1秒加1，用于确认定时中断正常运行）

int main(void)
{
	/*模块初始化*/
	Encoder_Init();		//编码器接口初始化（TIM3，PA6/PA7）
	Timer_Init();		//定时中断初始化（TIM2，1秒周期）
	
	while (1)
	{
		Encoder_CNT = (int16_t)TIM_GetCounter(TIM3);	//实时读取TIM3当前计数值，便于在Watch窗口即时观察
	}
}

/**
  * 函    数：TIM2中断函数
  * 参    数：无
  * 返 回 值：无
  * 注意事项：此函数为中断函数，无需调用，中断触发后自动执行
  *           函数名为预留的指定名称，可以从启动文件复制
  *           请确保函数名正确，不能有任何差异，否则中断函数将不能进入
  */
void TIM2_IRQHandler(void)
{
	if (TIM_GetITStatus(TIM2, TIM_IT_Update) == SET)		//判断是否是TIM2的更新事件触发的中断
	{
		Speed = Encoder_Get();								//每隔1秒读取一次编码器计数增量值并清零CNT，即为速度值
		Timer_Tick++;										//定时中断计数加1，用于验证TIM2中断正常工作
		TIM_ClearITPendingBit(TIM2, TIM_IT_Update);			//清除TIM2更新事件的中断标志位
															//中断标志位必须清除
															//否则中断将连续不断地触发，导致主程序卡死
	}
}

