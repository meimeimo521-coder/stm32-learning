/**
  ******************************************************************************
  * @file    Project/STM32F10x_StdPeriph_Template/stm32f10x_conf.h 
  * @author  MCD Application Team
  * @version V3.5.0
  * @date    08-April-2011
  * @brief   Library configuration file.
  ******************************************************************************
  * @attention
  *
  * THE PRESENT FIRMWARE WHICH IS FOR GUIDANCE ONLY AIMS AT PROVIDING CUSTOMERS
  * WITH CODING INFORMATION REGARDING THEIR PRODUCTS IN ORDER FOR THEM TO SAVE
  * TIME. AS A RESULT, STMICROELECTRONICS SHALL NOT BE HELD LIABLE FOR ANY
  * DIRECT, INDIRECT OR CONSEQUENTIAL DAMAGES WITH RESPECT TO ANY CLAIMS ARISING
  * FROM THE CONTENT OF SUCH FIRMWARE AND/OR THE USE MADE BY CUSTOMERS OF THE
  * CODING INFORMATION CONTAINED HEREIN IN CONNECTION WITH THEIR PRODUCTS.
  *
  * <h2><center>&copy; COPYRIGHT 2011 STMicroelectronics</center></h2>
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __STM32F10x_CONF_H
#define __STM32F10x_CONF_H

/* Includes ------------------------------------------------------------------*/
/* Uncomment/Comment the line below to enable/disable peripheral header file inclusion */
#include "stm32f10x_adc.h"   /* ADC 模数转换器 */
#include "stm32f10x_bkp.h"   /* BKP 备份寄存器（掉电保存） */
#include "stm32f10x_can.h"   /* CAN 控制器局域网总线 */
#include "stm32f10x_cec.h"   /* CEC 消费电子控制 */
#include "stm32f10x_crc.h"   /* CRC 循环冗余校验 */
#include "stm32f10x_dac.h"   /* DAC 数模转换器 */
#include "stm32f10x_dbgmcu.h"   /* DBGMCU 调试模块 */
#include "stm32f10x_dma.h"   /* DMA 直接存储器访问 */
#include "stm32f10x_exti.h"   /* EXTI 外部中断/事件 */
#include "stm32f10x_flash.h"   /* FLASH 片内闪存 */
#include "stm32f10x_fsmc.h"   /* FSMC 外部存储器控制器 */
#include "stm32f10x_gpio.h"   /* GPIO 通用输入输出 */
#include "stm32f10x_i2c.h"   /* I2C 集成电路总线 */
#include "stm32f10x_iwdg.h"   /* IWDG 独立看门狗 */
#include "stm32f10x_pwr.h"   /* PWR 电源控制 */
#include "stm32f10x_rcc.h"   /* RCC 复位与时钟控制 */
#include "stm32f10x_rtc.h"   /* RTC 实时时钟 */
#include "stm32f10x_sdio.h"   /* SDIO SD 卡接口 */
#include "stm32f10x_spi.h"   /* SPI 串行外设接口 */
#include "stm32f10x_tim.h"   /* TIM 定时器 */
#include "stm32f10x_usart.h"   /* USART 串口 */
#include "stm32f10x_wwdg.h"   /* WWDG 窗口看门狗 */
#include "misc.h" /* High level functions for NVIC and SysTick (add-on to CMSIS functions) */   /* NVIC 中断控制器与 SysTick 系统节拍 */

/* Exported types ------------------------------------------------------------*/
/* Exported constants --------------------------------------------------------*/
/* Uncomment the line below to expanse the "assert_param" macro in the 
   Standard Peripheral Library drivers code */
/* #define USE_FULL_ASSERT    1 */

/* Exported macro ------------------------------------------------------------*/
#ifdef  USE_FULL_ASSERT

/**
  * @brief  The assert_param macro is used for function's parameters check.
  * @param  expr: If expr is false, it calls assert_failed function which reports 
  *         the name of the source file and the source line number of the call 
  *         that failed. If expr is true, it returns no value.
  * @retval None
  */
  #define assert_param(expr) ((expr) ? (void)0 : assert_failed((uint8_t *)__FILE__, __LINE__))
/* Exported functions ------------------------------------------------------- */
  void assert_failed(uint8_t* file, uint32_t line);
#else
  #define assert_param(expr) ((void)0)
#endif /* USE_FULL_ASSERT */

#endif /* __STM32F10x_CONF_H */

/******************* (C) COPYRIGHT 2011 STMicroelectronics *****END OF FILE****/
