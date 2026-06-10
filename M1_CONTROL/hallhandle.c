/**
 * @file     hallhandle.c
 * @author   Motor TEAM
 * @brief    This file provides the HALL functions.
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
#define _HALL_HANDLE_C_

/** Files includes */
#include "hal_conf.h"
#include "hallhandle.h"
#include "Diagnose.h"
#include "board.h"

/**
 * @addtogroup MM32_User_Layer
 * @{
 */

/**
 * @addtogroup User_Main
 * @{
 */

/*------------------- Private variables ---------------*/
uint8_t ReadHallValue;
uint8_t PreHallValue;

HALLType HALL1 = HALLTYPE_DEFAULTS;
/*------------------ Private functions ----------------*/
uint8_t HALL_JudgeState(void);
uint8_t HALL_ReadHallPorts(void);
void HALLCheck(uint8_t HallValue);

/**
 * @brief    ? HALL_COMM_OFFSET ?????????? 5->4->6->2->3->1??
 */
uint8_t HallCommuteRemap(uint8_t raw)
{
#if HALL_COMM_OFFSET == 0u
	return raw;
#else
	{
		static const uint8_t HallSeq[6] = {5u, 4u, 6u, 2u, 3u, 1u};
		uint8_t i;	

		for (i = 0u; i < 6u; i++) {
			if (HallSeq[i] == raw) {
				return HallSeq[(i + (uint8_t)HALL_COMM_OFFSET) % 6u];
			}
		}
		return raw;
	}
#endif
}

/**
 * @brief    : This function describes the bldc hall detect.
 * @param    : None
 *                      
 * @retval   : None
 */
uint8_t HALL_JudgeState(void)
{
 uint8_t bReadValue1;
 uint8_t bReadValue2;
 uint8_t i,j;

	bReadValue1 = HALL_ReadHallPorts();
	
	for (i = 4,j=8; i > 0; i--)
	{
		if (--j == 0) 
				return bReadValue1; 
		
		bReadValue2 = HALL_ReadHallPorts();
		
		if (bReadValue1 != bReadValue2)
		{
			i = 4;
			bReadValue1 = bReadValue2;
		}
	}
	
	return bReadValue1;    
} 

/**
 * @brief    : This function describes the bldc hall detect.
 * @param    : None
 *                      
 * @retval   : None
 */
uint8_t HALL_ReadHallPorts(void)
{
	uint8_t HallA;
	uint8_t HallB;
	uint8_t HallC;
	uint8_t HallValue;
	/*For motors with 120 degrees of phase angle*/
	HallA = GPIO_ReadInputDataBit(HALLU_PORT,HALLU_PIN);
	HallB = GPIO_ReadInputDataBit(HALLV_PORT,HALLV_PIN);
	HallC = GPIO_ReadInputDataBit(HALLW_PORT,HALLW_PIN);
	
//	if(MOTORDIR == 1)
//	{
//		HallValue = HallB*4 + HallA*2 + HallC;  //CW
//	}
//	else
//	{
//		HallValue = 7-(HallB*4 + HallA*2 + HallC);
//	}
	
	if(MOTORDIR == 1)
	{
		HallValue = HallA*4 + HallC*2 + HallB;  //CW
	}
	else
	{
		HallValue = 7-(HallC*4 + HallB*2 + HallA);
	}
	
	return HallValue;
}

/****************************************************************
	Function Name��HALLModuleCalc
	Description��Hall angle compensation.
	Input��*u--Structure HALLType
	Output��none
****************************************************************/
void HALLCheck(uint8_t HallValue)
{
	if((HallValue == 0)||(HallValue == 7))	
	{
		FAULT.bit.HallFlag = 1;
	}
	else
	{
		FAULT.bit.HallFlag = 0;
	}
}
