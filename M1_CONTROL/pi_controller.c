/**
 * @file     pi_controller.c
 * @author   Motor TEAM
 * @brief    This file provides all the functions for bldc pi control.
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
#define _PI_CONTROLLER_C_

/** Files includes */
#include "pi_controller.h"
#include "parameter.h"

/*------------------- Private variables ---------------*/
tPIParm Speed;

/**
 * @brief    : This function describes the bldc PI control.
 * @param    : None
 *                      
 * @retval   : None
 */
void InitPI(void)
{	
	Speed.qOutMax = SYSCLK_HSI_60MHz / 2 / PWMFREQ;
	Speed.qOutMin = 0;
	Speed.qKp = 4096;		
	Speed.qKi = 16;
	Speed.qdSum = 0;
	Speed.qInMeas = 0;
	Speed.qOut = 0;
}

/**
 * @brief    : This function describes the bldc PI control.
 * @param    : pParm
 *                      
 * @retval   : None
 */
void CalcPI(tPIParm *pParm)
{
	signed int   Error;
	signed long  Up;
	signed long  Ui;
	
	//Calc Error
	Error = pParm->qInRef - pParm->qInMeas;
	
	//Calc proportional
	Up = (pParm-> qKp * Error)>>15;
	
	//Calc integral
	pParm->qdSum = pParm->qdSum + pParm->qKi* Error;
	
	//Limit integral 
	if(pParm->qdSum >= (pParm->qOutMax<<15))	
	{
		pParm->qdSum = (pParm->qOutMax<<15);
	}
	else if(pParm->qdSum <= (pParm->qOutMin<<15))
	{
		pParm->qdSum = (pParm->qOutMin<<15);
	}
	else
	{}
	
	Ui = pParm->qdSum>>15;
	
	//Out = Up + Ui 
	pParm->qOut = Up + Ui;
		
	//Out Limit
	if(pParm->qOut > pParm->qOutMax)
	{
		pParm->qOut = pParm->qOutMax ;
	}
	else if(pParm->qOut < pParm->qOutMin)
	{
		pParm->qOut = pParm->qOutMin;
	}
	else
	{
		
	}
}
