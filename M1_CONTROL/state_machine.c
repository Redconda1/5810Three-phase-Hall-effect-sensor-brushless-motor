/**
 * @file     StateMachine.c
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
/****************************************************************************************/
#include "state_machine.h"
#include "parameter.h"
#include "drv_pwm.h"
#include "bldc_drv.h"
#include "hallhandle.h"
#include "pi_controller.h"
#include "user_function.h"
#include "Diagnose.h"
#include "board.h"

/*******************************************************************************
 * Prototypes
 ******************************************************************************/
void M1_Fault(void);
void M1_Init (void);
void M1_Stop (void);
void M1_Run  (void);
void M1_RunTask(void);

static void M1_SwitchFaultStop(void);
static void M1_SwitchInitStop(void);
static void M1_SwitchStopRun(void);
static void M1_SwitchRunStop(void);
static void M1_SwitchInitFault(void);
static void M1_SwitchRunFault(void);
static void M1_SwitchStopFault(void);
static void M1_SwitchFaultStop(void);
/*******************************************************************************
 * Variables
 ******************************************************************************/
/*! @brief M1 structure */
m1_mainstate_t  eM1_MainState = MainState_Init;                 /* Main State */


/*! @brief Application sub-state function field  */
const pfcn_void_void s_STATE[4] = {M1_Fault, M1_Init, M1_Stop, M1_Run};

/*******************************************************************************
* Code
******************************************************************************/

/*!
 * @brief Fault state called in fast state machine
 *
 * @param void  No input parameter
 *
 * @return None
 */
void M1_Fault(void)
{
	Stop_Motor();
	if(FAULT.Byte == 0)
	{
		M1_SwitchFaultStop();	
	}
	else
	{}

}

/*!
 * @brief State initialization routine called in fast state machine
 *
 * @param void  No input parameter
 *
 * @return None
 */
static void M1_Init(void)
{
	if(FAULT.Byte != 0) //Fault
	{
		M1_SwitchInitFault();
	}
	else
	{
		if(RP.Out > 0)
		{ 
			TIM_CtrlPWMOutputs(TIM1, DISABLE);
			M1_SwitchInitStop();
		}
		else
		{
			Init_Parameter();
	//		M1_SwitchInitStop();
		}	
	}
}


/*!
 * @brief Stop state routine called in fast state machine
 *
 * @param void  No input parameter
 *
 * @return None
 */
static void M1_Stop(void)
{	
	if(FAULT.Byte != 0) //Fault
	{
		M1_SwitchStopFault();
	}
	else
	{
		Stop_Motor();
		if(RP.Out >0)
		{
			Init_Parameter();
			TIM_CtrlPWMOutputs(TIM1, ENABLE); 
			M1_SwitchStopRun();			
		}	
	}
}

/*!
 * @brief Run state routine called in fast state machine
 *
 * @param void  No input parameter
 *
 * @return None
 */
static void M1_Run(void)
{
	if(FAULT.Byte != 0) //Fault
	{
		M1_SwitchRunFault();
	}
	M1_RunTask();
	
	if(RP.Out == 0)
	{
		Stop_Motor();
		M1_SwitchRunStop();
	}	
}

/*!
 * @brief Switch from Fault to Stop state
 *
 * @param void  No input parameter
 *
 * @return None
 */
static void M1_SwitchFaultStop(void)
{
    /* Type the code to do when going from the FAULT to the INIT state */
    eM1_MainState = MainState_Stop;
}

/*!
 * @brief Switch from Run to Fault state
 *
 * @param void  No input parameter
 *
 * @return None
 */
static void M1_SwitchRunFault(void)
{
	  /* Type the code to do when going from the RUN to the FAULT state */
    eM1_MainState = MainState_Fault;
}

/*!
 * @brief Switch from Init to Fault state
 *
 * @param void  No input parameter
 *
 * @return None
 */
static void M1_SwitchInitFault(void)
{
    /* Type the code to do when going from the INIT to the FAULT state */
    eM1_MainState = MainState_Fault;
}

static void M1_SwitchStopFault(void)
{
    /* Type the code to do when going from the STOP to the FAULT state */
    eM1_MainState = MainState_Fault;
}

/*!
 * @brief Switch from Init to Stop state
 *
 * @param void  No input parameter
 *
 * @return None
 */
static void M1_SwitchInitStop(void)
{
    /* type the code to do when going from the INIT to the FAULT state */
    eM1_MainState = MainState_Stop;
}

/*!
 * @brief Switch from Stop to Run state
 *
 * @param void  No input parameter
 *
 * @return None
 */
static void M1_SwitchStopRun(void)
{
    /* type the code to do when going from the STOP to the RUN state */

    eM1_MainState = MainState_Run;

}


/*!
 * @brief Switch from Run to Stop state
 *
 * @param void  No input parameter
 *
 * @return None
 */
static void M1_SwitchRunStop(void)
{
    /* type the code to do when going from the RUN to the STOP state */

 eM1_MainState = MainState_Stop;

}

/*!
 * @brief Motor Run Task
 *
 * @param void  No input parameter
 *
 * @return None
 */
void M1_RunTask(void)
{
	SpeedFdk.NewData = HALL1.SpeedTemp;
	MovingAvgCal(&SpeedFdk);
	
	Speed.qInRef = RPValue.Act;
	Speed.qInMeas = SpeedFdk.Out;
	CalcPI(&Speed);

	/* 低参考转速区：PI 的 qOutMin=0，易把斩波打到接近 0 → 平均转矩不足失步(尤其占空<~50% 对应段) */
	if (RPValue.Act >= 100 && RPValue.Act <= SPEED_LOOP_MIN_PWM_REF_MAX) {
		if (Speed.qOut < (signed int)SPEED_LOOP_MIN_PWM_TICKS) {
			Speed.qOut = (signed int)SPEED_LOOP_MIN_PWM_TICKS;
		}
	}
}

/**
  * @}
*/

/**
  * @}
*/
