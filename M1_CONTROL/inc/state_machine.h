/****************************************************************************************
 * @file       statemachine.h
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
#include  "stdint.h"

/* 1 ------------------------------------------------------------------------
 宏函数定义
-------------------------------------------------------------------------- */

/* 1 end------------------------------------------------------------------ */

/* 2 ------------------------------------------------------------------------
 变量定义
-------------------------------------------------------------------------- */
#ifndef _0_MotorTask_C
#define __VAR_DEFINE  extern
#else
#define __VAR_DEFINE
#endif


#undef __VAR_DEFINE

/* 2 end------------------------------------------------------------------ */

/* 3 ------------------------------------------------------------------------
 函数定义
-------------------------------------------------------------------------- */
#ifndef _0_MotorTask_C
#define __FUN_DEFINE  extern
#else
#define __FUN_DEFINE
#endif
/* 3 end------------------------------------------------------------------ */


/*! @brief Pointer to function */
typedef void (*pfcn_void_void)(void);

/*! @brief States of machine enumeration */
typedef enum _m1_mainstate_t
{
    MainState_Fault = 0,
    MainState_Init  = 1,
    MainState_Stop  = 2,
    MainState_Run   = 3,
} m1_mainstate_t; /* Main States */


/*******************************************************************************
 * Definitions
 ******************************************************************************/
//#define MC_FAULT_I_DCBUS_OVER    0  /* OverCurrent fault flag */
//#define MC_FAULT_U_DCBUS_UNDER   1  /* Undervoltage fault flag */
//#define MC_FAULT_U_DCBUS_OVER    2  /* Overvoltage fault flag */
//#define MC_FAULT_LOAD_OVER       3  /* Overload fault flag */
//#define MC_FAULT_SPEED_OVER      4  /* Over speed fault flag */
//#define MC_FAULT_ROTOR_BLOCKED   5  /* Blocked rotor fault flag */
//#define MC_FAULT_PHASELESS       6 	/* Phasee less fault flag */

extern m1_mainstate_t  eM1_MainState;                 /* Main State */

/*! @brief Application sub-state function field - fast */
extern const pfcn_void_void s_STATE[4];






