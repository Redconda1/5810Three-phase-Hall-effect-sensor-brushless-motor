/**
 * @file     bldc_drv.c
 * @author   Motor TEAM
 * @brief    This file provides all the functions for bldc control.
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
#define _BLDC_DRV_C_

/** Files includes */
#include "drv_inc.h"
#include "bldc_drv.h"
#include "hallhandle.h"

/**
 * @addtogroup 
 * @{
 */
uint16_t ADRef = 0;
 
TIMFlagType TIMFlag;
ADC_components ADC_Structure; 
MovingAvgData SpeedFdk; 
MovingAvgData IdcFdk;
LoopCMP_T RPValue;
NormalizationType RP;

/**
 * @brief    : This function describes the bldc square wave change phase control.
 * @param      u8Value : hall state
 *                      
 * @retval   : None
 */
void MotorDrive(uint8_t u8Value)
{
	u8Value = HallCommuteRemap(u8Value);

	switch(u8Value)
	{
		case 5:		
			UH_VL_HPwmLOn();
		break;
		
		case 4:
			UH_WL_HPwmLOn();
		break;

		case 6:
			VH_WL_HPwmLOn();
		break;
		
		case 2:
			VH_UL_HPwmLOn();
		break;
		
		case 3:
			WH_UL_HPwmLOn();
		break;
		
		case 1:
			WH_VL_HPwmLOn();
		break;
		 
		default:
			TIM1->CCR1 = 0;
			TIM1->CCR2 = 0;
			TIM1->CCR3 = 0;
			
			PWMH_OFF_PWML_OFF;
			break;
	}
}

/**
 * @brief    : This function describes the moving average of the data.
 * @param      Data : data pointer
 *                      
 * @retval   : None
 */
void MovingAvgInit(MovingAvgData *Data)
{
	uint8_t i;
	
	for(i=0;i<32;i++)
	{
		Data->DataARR[i] = 0;
	}
	Data->NewData = 0;
	Data->Index = 0;
	Data->DataSum = 0;
	Data->Out = 0;
}

/**
 * @brief    : This function describes the moving average of the data.
 * @param      Data : data pointer
 *                      
 * @retval   : None
 */
void MovingAvgCal(MovingAvgData *Data)
{
	if(Data->Index >= 32)
	{
		Data->Index = 0;
	}
	
	Data->DataSum = Data->DataSum + Data->NewData - Data->DataARR[Data->Index];
	Data->DataARR[Data->Index] = Data->NewData;
	Data->Out = (int)(Data->DataSum>>5);
	Data->Index++;
}

/**
 * @brief    : This function describes the bldc speed acceleration curve.
 * @param    : None  
 *                      
 * @retval   : None
 */
void LoopCmp_Init(void)
{
	RPValue.Act = 0;
	RPValue.Dest = 0;
	RPValue.Max = 3800;
	RPValue.Min = 0;
	RPValue.Inc = 5;
	RPValue.Dec = 5;
}

/**
 * @brief    : This function describes the bldc speed acceleration curve.
 * @param      *u1 : data pointer
 *                      
 * @retval   : None
 */
void LoopCmp_Cal(LoopCMP_T *u1)
{
	if(u1->Act > u1->Dest)
	{
		u1->Act = u1->Act - u1->Dec;
	}
	else if(u1->Act < u1->Dest)
	{
		u1->Act = u1->Act + u1->Inc;
	}
	else
	{}
	
	if(u1->Act > u1->Max)
	{
		u1->Act = u1->Max;
	}
	else if(u1->Act < u1->Min)
	{
		u1->Act = u1->Min;
	}
	else
	{}
}

/**
 * @brief    : This function describes the bldc potentiometer normalization.
 * @param 	   Lowdata : 
 *				     highdata : 
 * 					   maxout : 
 * 			      *u : 
 *                      
 * @retval   : None
 */
void InitNormalization(u16 Lowdata,u16 highdata,u16 maxout,NormalizationType *u)
{
	u->MinIn = Lowdata; 			 
	u->MaxIn = highdata; 		 
	u->MaxOut = maxout;  		 
	u->Kslope = ((float)u->MaxOut)/(u->MaxIn - u->MinIn);  
	u->State = 0;
	u->OutEn = 0;
	u->Out = 0;
}

/**
 * @brief    : This function describes the bldc potentiometer normalization.
 * @param      value :    
 * 				     *u :    
 *                      
 * @retval   : None
 */
void CalcNormalization(u16 value,NormalizationType *u)
{
	u->In = value;

	if(u->In < (u->MinIn-50))	
	{
		u->State |= 1;
		u->Out = 0;
		
		if(u->State == 3)
		{
			u->State &= 1;
			u->OutEn = 0;
		}
	}
	else if((u->In > u->MinIn))	
	{
		u->State |= 2;
		u->Out = u->Kslope*(u->In - u->MinIn);
		
		if(u->Out > u->MaxOut)
		{
			u->Out = u->MaxOut;	
		}
		if(u->State == 3)
		{
			u->State &= 2;
			u->OutEn = 1;
		}
	}
	else	
	{

	}
}
