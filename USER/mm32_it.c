/**
 * @file     mm32_it.c
 * @author   Motor TEAM
 * @brief    This file provides the ITR functions and test samples.
 *
 * @attention
 *
 * THE EXISTING FIRMWARE IS ONLY FOR REFERENCE, WHICH IS DESIGNED TO PROVIDE
 * CUSTOMERS WITH CODING INFORMATION ABOUT THEIR PRODUCTS SO THEY CAN SAVE
 * TIME. THEREFORE, MINDMOTION SHALL NOT BE LIABLE FOR ANY DIRECT, INDIRECT OR
 * CONSEQUENTIAL DAMAGES ABOUT ANY CLAIMS ARISING OUT OF THE CONTENT OF SUCH
 * HARDWARE AND/OR THE USE OF THE CODING INFORMATION CONTAINED HEREIN IN
 * CONNECTION WITH PRODUCTS MADE BY CUSTOMERS.
 *
 * <H2><CENTER>&COPY; COPYRIGHT MINDMOTION </CENTER></H2>
 */

/** Define to prevent recursive inclusion */
#define _MM32_IT_C_

/** Files includes */
#include "parameter.h"
#include "drv_inc.h"
#include "hallhandle.h"
#include "bldc_drv.h"
#include "pi_controller.h"
#include "state_machine.h"
#include "Diagnose.h"
#include "systick.h"
#include "tim13_pwm_inputcapture.h"

/**
 * @addtogroup MM32_User_Layer
 * @{
 */
uint16_t CurZero = 0;
uint8_t Time1msCnt = 0;
uint16_t Time200msCnt = 0;
volatile uint32_t g_LastHallEdgeMs = 0;

/**
 * @addtogroup User_Main
 * @{
 */

void NVIC_Configure(uint8_t ch, uint8_t pri)
{
    NVIC_InitTypeDef  NVIC_InitStruct;

    /** Initialization ADC interrupt */
    NVIC_InitStruct.NVIC_IRQChannel = ch;
    NVIC_InitStruct.NVIC_IRQChannelPriority = pri;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);
}

void Interrupt_Init(void)
{
    /** Initialization Systick interrupt */
    NVIC_SetPriority(SysTick_IRQn, SYSTICK_INTERRUPT);
    /** Initialization ADC interrupt */
		NVIC_Configure(ADC_IRQn, ADC1_INTERRUPT);
		/** ADC EOF interrupt enabled */
		ADC_ITConfig(ADC1, ADC_IT_EOS, ENABLE);
		ADC_ClearITPendingBit(ADC1, ADC_IT_EOS);
    /** Initialization TIM interrupt */
    NVIC_Configure(TIM1_BRK_UP_TRG_COM_IRQn, TIM1_UPDATE_INTERRUPT);
    /** TIM Update interrupt enabled */
    TIM_ClearFlag(TIM1, TIM_FLAG_Update);
    TIM_ITConfig(TIM1, TIM_IT_Update, ENABLE);
    /** TIM Break interrupt enabled */
    TIM_ClearFlag(TIM1, TIM_FLAG_Break);
    TIM_ITConfig(TIM1, TIM_FLAG_Break, ENABLE);
    /** Initialization TIM2 interrupt */
    NVIC_Configure(TIM2_IRQn, TIM2_UPDATE_INTERRUPT);	
    /** TIM2 CC1 interrupt enabled */	
	  TIM_ClearFlag(TIM2, TIM_FLAG_CC1);
	  TIM_ITConfig(TIM2, TIM_IT_CC1, ENABLE);
    /** TIM2 Update interrupt enabled */	
    TIM_ClearFlag(TIM2, TIM_FLAG_Update);
		TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);

    NVIC_Configure(TIM13_IRQn, TIM13_INPWM_INTERRUPT);
    TIM_ClearFlag(TIM13, TIM_FLAG_CC1);
    TIM_ITConfig(TIM13, TIM_IT_CC1, ENABLE);
}


void SysTick_Handler(void)
{
    Clear_Over_Flag();
    Inc_Systicks();
    /* todo*/
}

void WWDG_IRQHandler(void) {}

void PVD_IRQHandler(void) {}

void PWM_IRQHandler(void) {}

void FLASH_IRQHandler(void) {}

void RCC_IRQHandler(void) {}

void EXTI0_1_IRQHandler(void) {}

void EXTI2_3_IRQHandler(void) {}

void EXTI4_15_IRQHandler(void) {}

void HWDIV_IRQHandler(void) {}

void DMA1_Channel1_IRQHandler(void) {}

void DMA1_Channel2_3_IRQHandler(void) {}

void DMA1_Channel4_5_IRQHandler(void) {}
	
uint16_t test = 0;
void ADC_IRQHandler(void) 
{
	static uint16_t PowerOn = 0;
	static uint32_t CurZeroSum = 0;
	static uint16_t CurZeroCnt = 0;

  if(ADC_GetITStatus(ADC1, ADC_IT_EOS))
  {
        /* todo*/		
		TIMFlag.PWMIn = 1;
		
		Time1msCnt++;
		Time200msCnt++;
		if(Time1msCnt >= PWMFREQ/1000)
		{
			Time1msCnt = 0;
			TIMFlag.Delay1ms = 1;
		}

		Time200msCnt++;
		if(Time200msCnt >= PWMFREQ/5)
		{
			Time200msCnt = 0;
			TIMFlag.Delay200ms = 1;
		}		
		
		if(PowerOn <= 511)
		{
			PowerOn++;
		}
		else if(PowerOn <= 1023)
		{
			/* 仅在关管、无驱动时累加，否则会把换相/泵升纹波平均进“零点”，小电流会偏几十 LSB */
			if (PowerOn == 512u) {
				CurZeroSum = 0;
				CurZeroCnt = 0;
			}
			/* 只依赖速度输出很小：避免 RPValue/占空等未就绪导致零点窗口失效 */
			if (SpeedFdk.Out < 200) {
				CurZeroSum += GET_ADC1_CH_VALUE(ISUM_CHANNEL);
				CurZeroCnt++;
			}
			PowerOn++;
		}
		else if(PowerOn == 1024)
		{
			if (CurZeroCnt > 0u) {
				CurZero = (uint16_t)(CurZeroSum / CurZeroCnt);
			} else {
				CurZero = GET_ADC1_CH_VALUE(ISUM_CHANNEL);
			}
			PowerOn++;
			CurZeroSum = 0;
			CurZeroCnt = 0;
		}
		else
		{		
			uint16_t raw_isum = GET_ADC1_CH_VALUE(ISUM_CHANNEL);
			ADC_Structure.VdcValue = GET_ADC1_CH_VALUE(VBUS_CHANNEL);
			/* VBUS 低通：过压/欠压判定用滤波值，抑制 PWM 纹波导致门限附近抖动 */
			{
				static uint16_t s_vbus_filt;
				uint16_t vraw = (uint16_t)ADC_Structure.VdcValue;
				if (s_vbus_filt == 0u) {
					s_vbus_filt = vraw;
				} else {
					/* 1/8 IIR: y = (7y + x)/8 */
					s_vbus_filt = (uint16_t)(((uint32_t)s_vbus_filt * 7u + (uint32_t)vraw) / 8u);
				}
				ADC_Structure.VdcValue = s_vbus_filt;
			}
			/* cache NTC raw for temperature diagnosis (run at low rate in main loop) */
			g_NtcAdcRawDbg = GET_ADC1_CH_VALUE(NTC_CHANNEL);

			/* 低速/停转时持续校正零点偏置：让 Idc 在“基本无电机电流”时贴近 0 */
			if (SpeedFdk.Out < 200) {
				CurZero = (uint16_t)(((uint32_t)CurZero * 7u + (uint32_t)raw_isum) / 8u);
			}

			ADC_Structure.IdcValue = (int16_t)((int32_t)raw_isum - (int32_t)CurZero);

			/* 对 Idc 做 32 点滑动平均，抑制由 1 LSB 量化带来的几十 mA 跳变 */
			IdcFdk.NewData = ADC_Structure.IdcValue;
			MovingAvgCal(&IdcFdk);
			ADC_Structure.VSP      = GET_ADC1_CH_VALUE(VR_CHANNEL);

			/* Over-current detect: Diagnose_IBUS_ADC is based on ADC code (IdcValue) */
			{
				/* 只在驱动占空足够时参与过流计数，避免停转/校零阶段噪声误触发 */
				if (RPValue.Act >= 100) {
					/* 用平均电流参与 OCP 判定，减少瞬时尖峰误触发 */
					int16_t idc = IdcFdk.Out;
					uint16_t idc_abs = (idc >= 0) ? (uint16_t)idc : (uint16_t)(-idc);
					Diagnose_IBUS_ADC(idc_abs);
				}
			}
			Diagnose_VBUS_ADC((uint16_t)ADC_Structure.VdcValue);

			/* 堵转电流限幅：仅当速度估计极低时斩波；SpeedFdk<300 会把正常低速也当堵转反复关管 */
			if (RPValue.Act >= 100 && SpeedFdk.Out < 70) {
				int16_t idc = IdcFdk.Out;
				uint16_t idc_abs = (idc >= 0) ? (uint16_t)idc : (uint16_t)(-idc);
				if (idc_abs >= (uint16_t)STALL_ILIM_IDC) {
					PWMH_OFF_PWML_OFF;
					TIM1->CCR1 = 0;
					TIM1->CCR2 = 0;
					TIM1->CCR3 = 0;
					ADC_ClearITPendingBit(ADC1, ADC_IT_EOS);
					return;
				}
			}

			/* If over-current flag set, cut PWM immediately (protect before next control actions) */
			if (FAULT.bit.OverIBUSFlag) {
				PWMH_OFF_PWML_OFF;
				TIM1->CCR1 = 0;
				TIM1->CCR2 = 0;
				TIM1->CCR3 = 0;
				ADC_ClearITPendingBit(ADC1, ADC_IT_EOS);
				return;
			}
		}	

		//low speed
		if(SpeedFdk.Out < 200)
		{
			if(RPValue.Act < 100)
			{
				PWMH_OFF_PWML_OFF
			}
			else
			{
				MotorDrive(ReadHallValue);
			}
		}		
		
		TIM1->CCR1 = Speed.qOut;
		TIM1->CCR2 = Speed.qOut;
		TIM1->CCR3 = Speed.qOut;
		
		ADC_ClearITPendingBit(ADC1, ADC_IT_EOS);	
	}		
}

void TIM1_BRK_UP_TRG_COM_IRQHandler(void)
{
    if(TIM_GetFlagStatus(TIM1, TIM_FLAG_Update))
    { 
        TIM_ClearFlag(TIM1, TIM_FLAG_Update);
        /* todo*/
    }
    if(TIM_GetFlagStatus(TIM1, TIM_FLAG_Break))
    {
			  FAULT.bit.BrakeFlag=1;
        TIM_ClearFlag(TIM1, TIM_FLAG_Break);
        /* todo*/
    }
}
void TIM1_CC_IRQHandler(void) {}

void TIM2_IRQHandler(void)
{
	static uint8_t i = 0;
	uint8_t j = 0;
	
  if(TIM_GetITStatus(TIM2, TIM_IT_CC1) != RESET) 	
	{
		g_LastHallEdgeMs = Get_Systick_Cnt();
		/* FG：按 TIM2 霍尔接口的硬件边沿计数，不依赖 HALL_JudgeState 去抖结果(否则常判 0/7 导致永不翻转) */
		Bsp_Fg_OnValidHallEdge();
		i++;
		if(i >= 6)
		{
			i = 0;
		}
		/*Hall change time capture*/
		HALL1.HallTime[i] = TIM2->CCR1;
		/*Read HALL value*/
		ReadHallValue = HALL_JudgeState();
		HALLCheck(ReadHallValue);
		HALL1.HallTimeSum = 0;
		for(j=0;j<6;j++)
		{
			HALL1.HallTimeSum += HALL1.HallTime[j];
		}
		/*Motor speed calculation*/
		HALL1.SpeedTemp = SPEEDX/HALL1.HallTimeSum;
		
		if(SpeedFdk.Out >= 200)
		{
			/* 若进入故障（例如过流），不要继续驱动，避免 Hall 噪声/抖动导致速度计算异常 */
			if(FAULT.Byte != 0u || FAULT.bit.OverIBUSFlag != 0u)
			{
				PWMH_OFF_PWML_OFF;
				TIM1->CCR1 = 0;
				TIM1->CCR2 = 0;
				TIM1->CCR3 = 0;
				SpeedFdk.Out = 0;
				MovingAvgInit(&SpeedFdk);
			}
			else
			{
				if(RPValue.Act < 100)
				{
					PWMH_OFF_PWML_OFF;
				}
				else
				{
					MotorDrive(ReadHallValue);
				}
			}
		}
		
		TIMFlag.HallDelay = 0;
		
		TIM_ClearITPendingBit(TIM2, TIM_IT_CC1); 
	}
	
	if(TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET)
	{
		TIMFlag.HallDelay++;
		if(TIMFlag.HallDelay >= HALL_LOST_UPDATE_MAX)	
		{
			TIMFlag.HallDelay = 0;
			HALL1.SpeedTemp = 0;
			SpeedFdk.Out = 0;
			MovingAvgInit(&SpeedFdk);
			Bsp_Fg_Stop();
		}
		TIM_ClearITPendingBit(TIM2,TIM_IT_Update); 
	}
}

void TIM3_IRQHandler(void) {}

void TIM13_IRQHandler(void)
{
    TIM13_DbgIrqEnter++;
    TIM13_PWM_InputCapture_IRQHandler();
}

void TIM14_IRQHandler(void) {}

void TIM16_IRQHandler(void) {}

void TIM17_IRQHandler(void) {}

void I2C1_IRQHandler(void) {}

void SPI1_IRQHandler(void) {}

void SPI2_IRQHandler(void) {}

void UART1_IRQHandler(void) {}

void UART2_IRQHandler(void) {}

void UART3_IRQHandler(void) {}
    
void FLEX_CAN_IRQHandler(void) {}
/**
  * @}
*/

/**
  * @}
*/
