#ifndef Diagnose_h
#define Diagnose_h

#include <stdint.h>
#include <stdbool.h>

/* PA9: BAT+ 经 100k+20k 分压，V(det)=Vbat/6，与 ADC_VREF 比较 */
/* 须与 board.h 中 ADC_VREF_MV 一致；若本文件先于 board 被包含，错误默认 3300 会导致过压门限整体偏高 */
#ifndef ADC_VREF_MV
#define ADC_VREF_MV  5000u
#endif

/*
 * 规格书（电机电源为 BAT+）：
 * 持续 0.5s：Vbat ≥ 18V±0.2 或 ≤ 8V±0.2 → 停机（Over/UnderVBUS）。
 * 恢复：Vbat 在 10V±0.2 ~ 14.8V 窗口内持续 0.5s → 清除过欠压标志（原 15.2V 上限实测易在 ~15.26V 即恢复，略收紧）。
 * ADC 码：raw = Vbat_mV * 4095 / (6 * ADC_VREF_MV)   （12bit 右对齐，满量程按 4095）
 */
/* 过压停机：规格为 Vbat ≥ 18V±0.2；原 18200mV 对应约 18.2V 门限，实测易拖到 ~18.7V 才停 */
#define VBAT_TRIP_OVER_MV    17500u
#define VBAT_TRIP_UNDER_MV    7600u
#define VBAT_RECOVER_LO_MV    9900u
#define VBAT_RECOVER_HI_MV   15000u

#define VBUS_ADC_RAW_OVER_GE    ((uint32_t)VBAT_TRIP_OVER_MV * 4095u / ((uint32_t)ADC_VREF_MV * 6u))
#define VBUS_ADC_RAW_UNDER_LE   ((uint32_t)VBAT_TRIP_UNDER_MV * 4095u / ((uint32_t)ADC_VREF_MV * 6u))
#define VBUS_ADC_RAW_OK_LO_GE   ((uint32_t)VBAT_RECOVER_LO_MV * 4095u / ((uint32_t)ADC_VREF_MV * 6u))
#define VBUS_ADC_RAW_OK_HI_LE   ((uint32_t)VBAT_RECOVER_HI_MV * 4095u / ((uint32_t)ADC_VREF_MV * 6u))

/* Software over-current threshold in ADC Idc codes.
 * With current calibration (IBUS_SENS_MV_PER_A in board.h), ~1A ≈ IdcAvg 50 in your log,
 * so 5A ≈ 250. Set a little higher as margin.
 */
#define IBUS_HIGH_VALUE		  260u
/* 过流恢复：滤波电流 ADC 码持续低于此值且满 sustain 后清 OverIBUSFlag（须 < IBUS_HIGH_VALUE 形成回差） */
#ifndef IBUS_OCP_CLEAR_LE
#define IBUS_OCP_CLEAR_LE     200u
#endif

/* 1：main 里约 1s 打印一次 VBUS 原始码与推算母线 mV，便于与万用表对比后改 ADC_VREF_MV */
#ifndef VBUS_PRINT_DEBUG
#define VBUS_PRINT_DEBUG  0
#endif

extern volatile uint16_t g_VbusAdcRawDbg;
extern uint32_t Vbus_Bat_mV_FromRaw(uint16_t raw);
extern volatile uint16_t g_NtcAdcRawDbg;
extern volatile int16_t  g_NtcTempCx10Dbg;
extern volatile uint16_t g_OcpTripIdc;
extern volatile uint8_t g_OcpTripCnt;
extern volatile uint8_t g_OcpTripValid;

typedef union {
				struct
				{
					unsigned OverVBUSFlag :1;			//Over voltage
					unsigned UnderVBUSFlag :1;	 		//Under voltage
					unsigned OverTempFlag :1;	 		//Over temperature
					unsigned OverIBUSFlag :1;			//Over current
					unsigned HallFlag :1;				//Hall fault
					unsigned LockedFlag :1;				//Rotor Locked
					unsigned BrakeFlag :1;				//Hardware fault
				}bit;
				uint8_t Byte;
} DiagFlag;

extern DiagFlag FAULT;
extern int8_t IbusAdjust;

extern void  Diagnose_IBUS_ADC(uint16_t I_ADCData);
extern void  Diagnose_VBUS_ADC(uint16_t V_ADCData);
extern void  Diagnose_Temp(uint16_t T_ADCData);
extern void  Diagnose_MotorBlock(void);

#endif
