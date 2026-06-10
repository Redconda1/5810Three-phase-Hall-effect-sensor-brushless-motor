/**
 * @file     user_function.c
 * @author   Motor TEAM
 * @brief    This file provides all the functions for the board level support package.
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
#define _USER_FUNCTION_C_

/** Files includes */
#include <stdio.h>
#include "user_function.h"
#include "board.h"
#include "drv_pwm.h"
#include "hallhandle.h"
#include "bldc_drv.h"
#include "pi_controller.h"
#include "Diagnose.h"

/* PB1_FUNCTION_MODE==0 时 printf 走 PB1/USART1_TX；==1 时 PB1 为 FG，fputc 丢弃输出 */
#if defined(__CC_ARM)
struct __FILE {
    int handle;
};
FILE __stdout;
#endif

int fputc(int ch, FILE *f)
{
    (void)f;
#if (PB1_FUNCTION_MODE == 0)
    while (USART_GetFlagStatus(DBG_UART, USART_FLAG_TXE) == RESET) {
    }
    USART_SendData(DBG_UART, (uint16_t)ch);
#endif
    return ch;
}

/**
 * @brief    : This function describes the initialize system parameters.
 * @param   : None     
 *              
 *              
 * @retval   : None
 */
void Init_Parameter(void)
{
	/* 清故障策略：
	 * - 欠压/过压/硬件刹车/锁死：必须保留（避免 <8V 时反复尝试启动；锁死需断电恢复）
	 * - 其余瞬态（过流/过温/霍尔）：允许在“重新启动”流程中清除
	 */
	{
		uint8_t keep =
		    (uint8_t)((FAULT.bit.OverVBUSFlag  ? 1u : 0u) << 0)
		  | (uint8_t)((FAULT.bit.UnderVBUSFlag ? 1u : 0u) << 1)
		  | (uint8_t)((FAULT.bit.LockedFlag    ? 1u : 0u) << 5)
		  | (uint8_t)((FAULT.bit.BrakeFlag     ? 1u : 0u) << 6);
		FAULT.Byte = keep;
	}
	g_OcpTripValid = 0;

		/*Initialize feedback speed filter array*/
		MovingAvgInit(&SpeedFdk);
		/*Initialize IBUS current filter array*/
		MovingAvgInit(&IdcFdk);
		/*Initialize PI parameters */
		InitPI();
		/*Initialize acceleration curve parameters*/
		LoopCmp_Init();
		InitNormalization(300,4096,3800,&RP);
		/*Read HALL value*/
		ReadHallValue = HALL_JudgeState();
		HALLCheck(ReadHallValue);
	
		SET_CCR1_VAL(0);  
		SET_CCR2_VAL(0);  
		SET_CCR3_VAL(0); 
}



