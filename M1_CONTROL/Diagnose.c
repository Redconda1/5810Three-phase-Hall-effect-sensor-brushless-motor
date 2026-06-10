/*******************************************************************************
Copyright (2020~2023),Mindmotion CO.,LTD 
FileName: Diagnose.c
Author: 
Date:   2022.08.25
Description: Over Current��Over Voltage��Under Voltage Detect
Version: v0.0

Function List: 
1.Diagnose_IBUS_ADC						Over Current Detect & Current Limitation
2.Diagnose_VBUS_ADC						Over Voltage��Under Voltage Detect

History: 2017/8/15 v0.0  build this moudle
*******************************************************************************/

/*-------------------- Includes -----------------------*/
#include "drv_inc.h"
#include "board.h"
#include "bldc_drv.h"
#include "Diagnose.h"
#include "parameter.h"
#include <math.h>

/* 过流锁存后，电流已正常时自动清除标志；否则 PWM 一直被 ISR 关掉，Fault=0x08 常驻且 I 很小 */
#ifndef IBUS_OCP_CLEAR_HOLD_MS
#define IBUS_OCP_CLEAR_HOLD_MS  50u
#endif
#define IBUS_OCP_CLEAR_SUSTAIN_N  ((uint32_t)PWMFREQ * IBUS_OCP_CLEAR_HOLD_MS / 1000u)

/*------------------- Private variables ---------------*/
DiagFlag FAULT;				
uint16_t MotorLocked_State = 0;
uint16_t MotorOCP_State = 0;

volatile uint16_t g_VbusAdcRawDbg;
volatile uint16_t g_NtcAdcRawDbg = 0;
volatile int16_t  g_NtcTempCx10Dbg = 0;
volatile uint16_t g_OcpTripIdc = 0;
volatile uint8_t g_OcpTripCnt = 0;
volatile uint8_t g_OcpTripValid = 0;

/* ADC ? TIM1 ????? PWMFREQ ?/? */
#define VBUS_FAULT_HOLD_MS     500u
#define VBUS_FAULT_SUSTAIN_N   ((uint32_t)PWMFREQ * VBUS_FAULT_HOLD_MS / 1000u)

uint32_t Vbus_Bat_mV_FromRaw(uint16_t raw)
{
	return (uint32_t)raw * (uint32_t)ADC_VREF_MV * 6u / 4095u;
}

/****************************************************************
	Function Name��Diagnose_IBUS_ADC
	Description��Over Current Protect		AD:18.6 --- 1A
	Input��none
	Output��none
****************************************************************/
void Diagnose_IBUS_ADC(uint16_t I_ADCData)
{
	static uint32_t ocp_recover_cnt;

	if (I_ADCData >= IBUS_HIGH_VALUE) {
		MotorOCP_State++;
		ocp_recover_cnt = 0u;
	} else {
		MotorOCP_State = 0;
	}

	/* sustain a short time to avoid spike false-trigger */
	if (MotorOCP_State >= 8) {
		if (FAULT.bit.OverIBUSFlag == 0u) {
			g_OcpTripIdc = I_ADCData;
			g_OcpTripCnt = (uint8_t)MotorOCP_State;
			g_OcpTripValid = 1u;
		}
		FAULT.bit.OverIBUSFlag = 1u;
		ocp_recover_cnt = 0u;
	}

	if (FAULT.bit.OverIBUSFlag) {
		if (I_ADCData <= IBUS_OCP_CLEAR_LE) {
			if (ocp_recover_cnt < IBUS_OCP_CLEAR_SUSTAIN_N) {
				ocp_recover_cnt++;
			}
			if (ocp_recover_cnt >= IBUS_OCP_CLEAR_SUSTAIN_N) {
				FAULT.bit.OverIBUSFlag = 0u;
				ocp_recover_cnt = 0u;
				g_OcpTripValid = 0u;
				MotorOCP_State = 0;
			}
		} else {
			ocp_recover_cnt = 0u;
		}
	} else {
		ocp_recover_cnt = 0u;
	}
}

/****************************************************************
	Function Name��Diagnose_VBUS_ADC
	Description��Over Voltage��Under Voltage Protect
	Input��none
	Output��none
****************************************************************/
void Diagnose_VBUS_ADC(uint16_t V_ADCData)
{
	static uint32_t ov_cnt;
	static uint32_t uv_cnt;
	static uint32_t ok_cnt;

	g_VbusAdcRawDbg = V_ADCData;

	if (FAULT.bit.OverVBUSFlag || FAULT.bit.UnderVBUSFlag) {
		ov_cnt = 0;
		uv_cnt = 0;
		if ((uint32_t)V_ADCData >= VBUS_ADC_RAW_OK_LO_GE
		    && (uint32_t)V_ADCData <= VBUS_ADC_RAW_OK_HI_LE) {
			if (ok_cnt < VBUS_FAULT_SUSTAIN_N) {
				ok_cnt++;
			}
			if (ok_cnt >= VBUS_FAULT_SUSTAIN_N) {
				FAULT.bit.OverVBUSFlag  = 0;
				FAULT.bit.UnderVBUSFlag = 0;
				ok_cnt = 0;
			}
		} else {
			ok_cnt = 0;
		}
		return;
	}

	ok_cnt = 0;
	if ((uint32_t)V_ADCData >= VBUS_ADC_RAW_OVER_GE) {
		if (ov_cnt < VBUS_FAULT_SUSTAIN_N) {
			ov_cnt++;
		}
	} else {
		ov_cnt = 0;
	}
	if ((uint32_t)V_ADCData <= VBUS_ADC_RAW_UNDER_LE) {
		if (uv_cnt < VBUS_FAULT_SUSTAIN_N) {
			uv_cnt++;
		}
	} else {
		uv_cnt = 0;
	}

	if (ov_cnt >= VBUS_FAULT_SUSTAIN_N) {
		FAULT.bit.OverVBUSFlag = 1;
		ov_cnt = 0;
		uv_cnt = 0;
	}
	if (uv_cnt >= VBUS_FAULT_SUSTAIN_N) {
		FAULT.bit.UnderVBUSFlag = 1;
		ov_cnt = 0;
		uv_cnt = 0;
	}
}


/****************************************************************
	Function Name��Diagnose_MotorLocked
	Description��Motor Locked Protect
	Input��none
	Output��none										
****************************************************************/
void  Diagnose_MotorBlock(void)
{
	int16_t  idc_avg = IdcFdk.Out;
	uint16_t idc_abs = (idc_avg < 0) ? (uint16_t)(-(int32_t)idc_avg) : (uint16_t)idc_avg;

	/* 外部 PWM 有效且为低速指令时不再累计 MotorBlock（内部 ADRef 时 PeriodUs 一般为 0） */
	if (HostPwm_PeriodUs != 0u
	    && HostPwm_DutyPermil >= HOST_PWM_LOWCMD_MIN_PERMIL
	    && HostPwm_DutyPermil <= HOST_PWM_LOWCMD_MAX_PERMIL) {
		MotorLocked_State = 0u;
		return;
	}

	MotorLocked_State <<= 1;

	/* 原判据 SpeedFdk<300 在“正常低速”目标下长期成立，易误判锁死导致停机/像重启。
	 * 改为：给定已较高、速度几乎为 0、且滤波电流持续很大，才累计堵转位。 */
	if ((RPValue.Act >= 450)
	    && (SpeedFdk.Out < 80)
	    && (idc_abs >= 2800u)) {
		MotorLocked_State |= 0x0001;
	} else {
		MotorLocked_State &= 0xfffe;
	}
	
	MotorLocked_State = MotorLocked_State&0x3FF;
	
	if(MotorLocked_State == 0x3FF)
	{
		FAULT.bit.LockedFlag = 1;
	}
	else if(MotorLocked_State == 0)
	{
//		FAULT.bit.LockedFlag  = 0;
	}
	else
	{}
}

/****************************************************************
	Function Name��Diagnose_Temp
	Description��Over Temperature Protect
	Input��none
	Output��none
****************************************************************/
void Diagnose_Temp(uint16_t T_ADCData)
{
	/* NTC: R32=10k pull-up to VCC, NTC=100k to GND (node to ADC).
	 * Convert ADC->Rntc->Temp using Beta model, then enforce -20~50℃ operating range.
	 */
	const float vref = (float)ADC_VREF_MV;
	const float adc  = (float)T_ADCData;
	float v = adc * vref / 4095.0f;
	if (v <= 1.0f || v >= (vref - 1.0f)) {
		return;
	}

	/* divider: V = Vref * Rntc / (Rpullup + Rntc)  => Rntc = Rpullup * V / (Vref - V) */
	const float Rpull = 10000.0f;
	const float R0    = 100000.0f;  /* 100k @ 25C */
	const float Beta  = 3950.0f;    /* typical; adjust if your NTC differs */
	const float T0    = 298.15f;
	float Rntc = Rpull * v / (vref - v);

	float invT = (1.0f / T0) + (1.0f / Beta) * logf(Rntc / R0);
	float Tc   = (1.0f / invT) - 273.15f;

	g_NtcAdcRawDbg = T_ADCData;
	g_NtcTempCx10Dbg = (int16_t)(Tc * 10.0f);

	if (Tc < -20.0f || Tc > 50.0f) {
		FAULT.bit.OverTempFlag = 1u;
	} else {
		FAULT.bit.OverTempFlag = 0u;
	}
}

