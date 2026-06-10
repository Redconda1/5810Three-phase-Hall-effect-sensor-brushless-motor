/**
 * @file     bldc_drv.h
 * @author   Motor TEAM
 * @brief    This file provides all the functions prototypes for bldc control.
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
#ifndef __BLDC_DRV_H
#define __BLDC_DRV_H

/** Files includes */
#include <string.h>
#include <stdint.h>

/** Interrupt priorities */

typedef struct
{
  uint8_t  PWMIn;              
  uint8_t  Delay1ms;         
  uint8_t  Delay200ms; 
	uint8_t  HallDelay; 
}
TIMFlagType;

typedef struct
{ 
	int16_t VSP;
	int16_t	VdcValue;
	int16_t IdcValue;
	int16_t IaValue;
	int16_t IbValue;
	int16_t IcValue;
}ADC_components; 

typedef struct
{
	int16_t	NewData;
	uint8_t	Index;
	int16_t DataARR[32];
	int32_t DataSum;
	int16_t	Out;
}MovingAvgData;

typedef struct
{
	int16_t Dest;		//�ο�Ŀ����
	int16_t Act;		//ʵ��ʹ����
	int16_t Max;		//�������ֵ
	int16_t Min;		//��С����ֵ
	int16_t Inc;		//���ٲ���
	int16_t Dec;		//���ٲ���
}LoopCMP_T; 

typedef struct
{
	uint16_t In;             //����ֵ
	uint16_t MaxIn;          //���ֵ��Чֵ
	uint16_t MinIn;          //��Сֵ��Чֵ		
	uint16_t MaxOut;         //��Ӧ����������ֵ
	uint16_t Out;            //���ֵ
	uint8_t  OutEn;          //���ʹ�ܱ�־
	uint8_t  State;          //����״̬
	float Kslope;       //��Ӧб��
}
NormalizationType; //������һ������ر���

extern uint16_t ADRef;

extern TIMFlagType TIMFlag;
extern ADC_components ADC_Structure; 
extern MovingAvgData SpeedFdk; 
extern MovingAvgData IdcFdk;
extern LoopCMP_T RPValue;
extern NormalizationType RP;

extern void MotorDrive(uint8_t u8Value);
extern void MovingAvgInit(MovingAvgData *Data);
extern void MovingAvgCal(MovingAvgData *Data);
extern void LoopCmp_Init(void);
extern void LoopCmp_Cal(LoopCMP_T *u1);
extern void InitNormalization(uint16_t Lowdata,uint16_t highdata,uint16_t maxout,NormalizationType *u);
extern void CalcNormalization(uint16_t value,NormalizationType *u);


/**
  * @}
*/

/**
  * @}
*/


#endif
