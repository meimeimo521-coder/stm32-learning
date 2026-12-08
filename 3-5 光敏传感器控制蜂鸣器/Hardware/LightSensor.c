#include "stm32f10x.h"                  // Device header

/*暗的判定阈值，0~4095，先按 2000 试，实测后自己调*/
#define LS_DARK_LEVEL	2000

/**
  * 函    数：光敏传感器初始化（PA0 → ADC1_IN0）
  * 参    数：无
  * 返 回 值：无
  */
void LightSensor_Init(void)
{
	/*开启时钟*/
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);		//开启ADC1的时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);		//开启GPIOA的时钟
	
	RCC_ADCCLKConfig(RCC_PCLK2_Div6);							//ADCCLK = 72MHz / 6 = 12MHz
	
	/*GPIO初始化：PA0 模拟输入*/
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	/*ADC初始化*/
	ADC_InitTypeDef ADC_InitStructure;
	ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;
	ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
	ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
	ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;
	ADC_InitStructure.ADC_ScanConvMode = DISABLE;
	ADC_InitStructure.ADC_NbrOfChannel = 1;
	ADC_Init(ADC1, &ADC_InitStructure);
	
	ADC_Cmd(ADC1, ENABLE);
	
	/*ADC校准*/
	ADC_ResetCalibration(ADC1);
	while (ADC_GetResetCalibrationStatus(ADC1) == SET);
	ADC_StartCalibration(ADC1);
	while (ADC_GetCalibrationStatus(ADC1) == SET);
}

/**
  * 函    数：读取光敏传感器原始值
  * 参    数：无
  * 返 回 值：0~4095，光照强弱的对应关系需实测确认
  */
uint16_t LightSensor_GetValue(void)
{
	ADC_RegularChannelConfig(ADC1, ADC_Channel_0, 1, ADC_SampleTime_55Cycles5);
	ADC_SoftwareStartConvCmd(ADC1, ENABLE);
	while (ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET);
	return ADC_GetConversionValue(ADC1);
}

/**
  * 函    数：获取光敏传感器的数字状态
  * 参    数：无
  * 返 回 值：1 = 暗（需要报警），0 = 亮
  * 注意事项：如果实测发现"亮的时候数值反而小"，把下面的 < 改成 >
  */
uint8_t LightSensor_Get(void)
{
	if (LightSensor_GetValue() < LS_DARK_LEVEL)
	{
		return 1;
	}
	return 0;
}
