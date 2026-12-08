#include "stm32f10x.h"                  // Device header
#include "Delay.h"

/* ==================== 硬件连接 ====================
   HW-040 旋转编码器      蓝板
   GND        ->   GND
   +          ->   3.3V
   CLK (A)    ->   PB12
   DT  (B)    ->   PB13
   SW  (按键)  ->   PB14
   ==================================================== */

/* 这两个是全局变量，在 Keil 的 Watch 窗口里随时都能看到 */
volatile int16_t Encoder_Value = 0;        /* 当前数值 0~100，转旋钮会变 */
volatile int16_t Encoder_Step = 0;         /* 最近一次转动的格数 */

/* 四分之一周期累计值，中断里改，主循环里取（全局，方便 Watch 观察） */
volatile int16_t Encoder_Count;
/* 上一次 A/B 的组合状态，(A<<1)|B */
static volatile uint8_t Encoder_LastState;

/* 状态机表：索引 = (上次状态 << 2) | 当前状态
   状态 0=00  1=01  2=10  3=11
   只有合法的格雷码跳变才加减 1，抖动产生的非法跳变记 0 */
static const int8_t Encoder_Table[16] =
{
	 0, -1,  1,  0,
	 1,  0,  0, -1,
	-1,  0,  0,  1,
	 0,  1, -1,  0
};

/**
  * @brief  PC13 板载 LED 初始化（低电平点亮）
  */
static void LED_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);

	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;
	GPIO_Init(GPIOC, &GPIO_InitStructure);

	GPIO_SetBits(GPIOC, GPIO_Pin_13);          /* 默认熄灭 */
}

/**
  * @brief  旋转编码器初始化（A/B 用外部中断，按键用普通上拉输入）
  */
static void Encoder_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	EXTI_InitTypeDef EXTI_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, ENABLE);

	/* PB12(A) PB13(B) PB14(SW) 都设成上拉输入 */
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_14;
	GPIO_Init(GPIOB, &GPIO_InitStructure);

	/* 记录初始状态，避免一上电就多算 */
	Encoder_LastState = (uint8_t)((GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_12) << 1)
	                             | GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_13));

	/* PB12 / PB13 映射到 EXTI 第 12 / 13 线 */
	GPIO_EXTILineConfig(GPIO_PortSourceGPIOB, GPIO_PinSource12);
	GPIO_EXTILineConfig(GPIO_PortSourceGPIOB, GPIO_PinSource13);

	EXTI_InitStructure.EXTI_Line = EXTI_Line12 | EXTI_Line13;
	EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
	EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising_Falling;   /* 双边沿 */
	EXTI_InitStructure.EXTI_LineCmd = ENABLE;
	EXTI_Init(&EXTI_InitStructure);

	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	NVIC_InitStructure.NVIC_IRQChannel = EXTI15_10_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
	NVIC_Init(&NVIC_InitStructure);
}

/**
  * @brief  EXTI 10~15 中断服务函数（A/B 两个通道都用这个）
  */
void EXTI15_10_IRQHandler(void)
{
	uint8_t a, b, now;

	if (EXTI_GetITStatus(EXTI_Line12) == SET || EXTI_GetITStatus(EXTI_Line13) == SET)
	{
		a = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_12);
		b = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_13);
		now = (uint8_t)((a << 1) | b);

		Encoder_Count += Encoder_Table[(Encoder_LastState << 2) | now];
		Encoder_LastState = now;

		EXTI_ClearITPendingBit(EXTI_Line12);
		EXTI_ClearITPendingBit(EXTI_Line13);
	}
}

/**
  * @brief  取转过的格数：正数顺时针，负数逆时针，读一次清一次
  */
static int16_t Encoder_Get(void)
{
	int16_t raw, steps;

	raw = Encoder_Count;
	steps = raw / 4;                 /* 一格 = 4 个四分之一周期 */
	Encoder_Count = (int16_t)(raw - steps * 4);

	return steps;
}

/**
  * @brief  按键读取（带消抖，阻塞式，按下并松手后返回 1）
  */
static uint8_t Encoder_GetButton(void)
{
	if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_14) == 0)
	{
		Delay_ms(20);
		if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_14) == 0)
		{
			while (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_14) == 0);
			Delay_ms(20);
			return 1;
		}
	}
	return 0;
}

int main(void)
{
	LED_Init();
	Encoder_Init();

	while (1)
	{
		Encoder_Step = Encoder_Get();
		if (Encoder_Step != 0)
		{
			Encoder_Value += Encoder_Step;
			if (Encoder_Value < 0)		{ Encoder_Value = 0; }		/* 限幅 0~100 */
			if (Encoder_Value > 100)	{ Encoder_Value = 100; }
		}

		if (Encoder_GetButton())		/* 按下按键：翻转 PC13 作为反馈 */
		{
			if (GPIO_ReadOutputDataBit(GPIOC, GPIO_Pin_13) == 0)
			{
				GPIO_SetBits(GPIOC, GPIO_Pin_13);
			}
			else
			{
				GPIO_ResetBits(GPIOC, GPIO_Pin_13);
			}
		}
	}
}
