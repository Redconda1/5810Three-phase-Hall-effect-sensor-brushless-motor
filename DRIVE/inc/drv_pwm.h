/** 
 * @file     drv_pwm.h
 * @author   Motor TEAM
 * @brief    This file provides all the driver functions prototypes for the PWM.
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
#ifndef __DRV_PWM_H
#define __DRV_PWM_H

/** Files includes */
#include "mm32_device.h"
#include "HAL_conf.h"

/** 
 * @addtogroup MM32_Hardware_Driver_Layer
 * @{
 */

/** 
 * @addtogroup Drv_PWM
 * @{
 */
#define CHANNLLOW       4  //TIME1 TIME2-CCMR1,CCMR2
#define CHANNLHIGH      5  //TIME1 TIME2-CCMR1,CCMR2
#define PWM1ENBLE       6  //TIME1 TIME2-CCMR1,CCMR2

#define SET_CCR1_VAL(Value)         WRITE_REG(TIM1->CCR1, Value)
#define SET_CCR2_VAL(Value)         WRITE_REG(TIM1->CCR2, Value)
#define SET_CCR3_VAL(Value)         WRITE_REG(TIM1->CCR3, Value)
#define SET_CCR4_VAL(Value)         WRITE_REG(TIM1->CCR4, Value)

#define READ_TIM1_UPDATE_FLAG()     READ_BIT(TIM1->SR, TIM_IT_Update)
#define CLEAN_TIM1_UPDATE_FLAG()    CLEAR_BIT(TIM1->SR, TIM_IT_Update)

#define TIM1_BREAK_ENABLE()         SET_BIT(TIM1->BDTR,TIM_BDTR_BKE)
#define TIM1_BREAK_DISABLE()        CLEAR_BIT(TIM1->BDTR,TIM_BDTR_BKE)
#define READ_TIM1_BREAK_FLAG()      READ_BIT(TIM1->SR, TIM_IT_Break)
#define CLEAN_TIM1_BREAK_FLAG()     CLEAR_BIT(TIM1->SR, TIM_IT_Break)


//========PWM1 2 3通道输出使能位操作===================================== 
#define     PWMU_Enb    TIM1->CCER |= (uint16_t)(((uint16_t)TIM_CCER_CC1E_Msk )) 
#define     PWMU_Dis    TIM1->CCER &= (uint16_t)(~((uint16_t)TIM_CCER_CC1E_Msk )) 
#define     PWMV_Enb    TIM1->CCER |= (uint16_t)(((uint16_t)TIM_CCER_CC2E_Msk )) 
#define     PWMV_Dis    TIM1->CCER &= (uint16_t)(~((uint16_t)TIM_CCER_CC2E_Msk )) 
#define     PWMW_Enb    TIM1->CCER |= (uint16_t)(((uint16_t)TIM_CCER_CC3E_Msk )) 
#define     PWMW_Dis    TIM1->CCER &= (uint16_t)(~((uint16_t)TIM_CCER_CC3E_Msk ))  

#define     PWMUVW_Enb  TIM1->CCER |= (uint16_t)(((uint16_t)(TIM_CCER_CC1E_Msk |TIM_CCER_CC2E_Msk |TIM_CCER_CC3E_Msk )))
#define     PWMUVW_Dis  TIM1->CCER &= (uint16_t)(~((uint16_t)(TIM_CCER_CC1E_Msk |TIM_CCER_CC2E_Msk |TIM_CCER_CC3E_Msk ))) 

#define  		UL_ON             GPIO_SetBits(BLDC1_UL_PORT, BLDC1_UL_PIN)
#define  		VL_ON             GPIO_SetBits(BLDC1_VL_PORT, BLDC1_VL_PIN)
#define  		WL_ON             GPIO_SetBits(BLDC1_WL_PORT, BLDC1_WL_PIN)
#define  		UL_OFF            GPIO_ResetBits(BLDC1_UL_PORT, BLDC1_UL_PIN)
#define  		VL_OFF            GPIO_ResetBits(BLDC1_VL_PORT, BLDC1_VL_PIN)
#define  		WL_OFF            GPIO_ResetBits(BLDC1_WL_PORT, BLDC1_WL_PIN)   


    
    

#define  		PWM_OFF_L_OFF     UL_OFF; VL_OFF; WL_OFF; PWMUVW_Dis;
#define  		PWM_ON_L_OFF      UL_OFF; VL_OFF; WL_OFF; PWMUVW_Enb;
#define  		PWM_OFF_L_ON      UL_ON; VL_ON; WL_ON; PWMUVW_Dis;

#define  		PWMUH_ON_VL_ON		UL_OFF; WL_OFF; PWMUVW_Dis; PWMU_Enb; VL_ON;  
#define  		PWMUH_ON_WL_ON		UL_OFF; VL_OFF; PWMUVW_Dis; PWMU_Enb; WL_ON;
#define  		PWMVH_ON_WL_ON  	UL_OFF; VL_OFF; PWMUVW_Dis; PWMV_Enb; WL_ON;
#define  		PWMVH_ON_UL_ON   	VL_OFF; WL_OFF; PWMUVW_Dis; PWMV_Enb; UL_ON;
#define  		PWMWH_ON_UL_ON   	VL_OFF; WL_OFF; PWMUVW_Dis; PWMW_Enb; UL_ON;
#define  		PWMWH_ON_VL_ON   	UL_OFF; WL_OFF; PWMUVW_Dis; PWMW_Enb; VL_ON;


//========PWM1 2 3通道互补输出使能位操作===================================== 
#define     PWMUN_Enb   TIM1->CCER |= (uint16_t)(((uint16_t)TIM_CCER_CC1NE_Msk )) 
#define     PWMUN_Dis   TIM1->CCER &= (uint16_t)(~((uint16_t)TIM_CCER_CC1NE_Msk )) 
#define     PWMVN_Enb   TIM1->CCER |= (uint16_t)(((uint16_t)TIM_CCER_CC2NE_Msk )) 
#define     PWMVN_Dis   TIM1->CCER &= (uint16_t)(~((uint16_t)TIM_CCER_CC2NE_Msk )) 
#define     PWMWN_Enb   TIM1->CCER |= (uint16_t)(((uint16_t)TIM_CCER_CC3NE_Msk )) 
#define     PWMWN_Dis   TIM1->CCER &= (uint16_t)(~((uint16_t)TIM_CCER_CC3NE_Msk ))

#define     PWMUVWN_Enb TIM1->CCER |= (uint16_t)(((uint16_t)(TIM_CCER_CC1NE_Msk |TIM_CCER_CC2NE_Msk |TIM_CCER_CC3NE_Msk )))
#define     PWMUVWN_Dis TIM1->CCER &= (uint16_t)(~((uint16_t)(TIM_CCER_CC1NE_Msk |TIM_CCER_CC2NE_Msk |TIM_CCER_CC3NE_Msk ))) 

#define  		PWMH_OFF_PWML_ON    PWMUVW_Dis; 	PWMUVWN_Enb;
#define  		PWMH_ON_PWML_OFF    PWMUVWN_Dis;	PWMUVW_Enb;
#define  		PWMH_OFF_PWML_OFF   PWMUVWN_Dis;	PWMUVW_Dis;
#define  		PWMH_ON_PWML_ON     PWMUVWN_Enb;	PWMUVW_Enb;

extern void Drv_Pwm_Init(TIM_TypeDef * pTim, uint16_t u16Period,uint16_t u16DeadTime);
extern void Stop_Motor(void);

extern void UH_VL_HPwmLOn(void);
extern void WH_UL_HPwmLOn(void);
extern void WH_VL_HPwmLOn(void);
extern void VH_WL_HPwmLOn(void);
extern void UH_WL_HPwmLOn(void);
extern void VH_UL_HPwmLOn(void);


/**
  * @}
*/

/**
  * @}
*/

#endif
