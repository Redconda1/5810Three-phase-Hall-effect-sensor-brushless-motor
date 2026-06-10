/**
 * @file     board.h
 * @author   Motor TEAM
 * @brief    This file provides all the functions prototypes for the board level support package.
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
#ifndef __BOARD_H
#define __BOARD_H

/** Files includes */
#include <stdio.h>
#include "mm32_device.h"
#include "hal_conf.h"

/** Interrupt priorities */
/**
 * The order of priority decreases from small to large
 * 0 : highest priority-first
 */
#define SYSTICK_INTERRUPT           (3)
#define TIM1_UPDATE_INTERRUPT       (2)
#define ADC1_INTERRUPT              (1)
#define TIM2_UPDATE_INTERRUPT       (0)
/** 主机 PWM 捕获：须高于 TIM1/ADC，否则高占空+重负载时易 CC1OF，per 变 2 倍、d 被腰斩 */
#define TIM13_INPWM_INTERRUPT       (0)

/** ADC (datasheet additional function names) */
/** PA9 -> ADC_IN9，BAT+ 经 100k+20k 分压 (Vdet=Vbat/6)，过欠压见 Diagnose_VBUS_ADC */
#ifndef ADC_VREF_MV
#define ADC_VREF_MV                 5000u
#endif
#define VBUS_CHANNEL                ADC_Channel_9
#define VBUS_RANK                   (0)

/**
 * IBUS 电流：片内 OPA2 输出在 PA5，但本芯片 ADC 采电流走 PB0 / ADC_IN5（与官方例程一致）。
 * PA3/PA4/PA5 仍须在 Bsp_Op_Init 配成模拟口并打开 OPA2。
 */
#define ISUM_CHANNEL                ADC_Channel_5
#define ISUM_RANK                   (1)

/**
 * IBUS 电流灵敏度（仅增量）：PB0 上相对零点的电压变化，单位 mV/A。
 * Idc = raw - CurZero 时：I_mA ≈ Idc * ADC_VREF_MV * 1000 / (4095 * IBUS_SENS_MV_PER_A)
 * 理论约 140（20mΩ×OPA 网络），务必用电流表在已知负载下标定该宏。
 * 小电流读数偏大通常是 CurZero 在 PWM/换相时被污染；勿用盲目增大 IBUS_SENS 来“对齐”毫安级电流。
 */
#ifndef IBUS_SENS_MV_PER_A
/* 标定灵敏度（PB0 ADC 增量对应电流增量）：mV/A
 * 你反馈电源侧电流约 600mA 时，打印约 1200mA（约 2 倍），将灵敏度翻倍可把读数减半。
 * 后续建议用 ≥1A 的稳态点再次标定该值。
 */
#define IBUS_SENS_MV_PER_A          60u
#endif

/* ---------- 堵转/低速电流限幅（基于 Idc ADC 码） ---------- */
#ifndef STALL_ILIM_MA
#define STALL_ILIM_MA               2500u  /* 堵转最高输入电流 2.5A */
#endif

/* Idc_code ≈ I_mA * 4095 * IBUS_SENS_MV_PER_A / (ADC_VREF_MV * 1000) */
#define IBUS_IDC_FROM_MA(ma)  ((uint16_t)(((uint64_t)(ma) * 4095u * (uint64_t)IBUS_SENS_MV_PER_A) / ((uint64_t)ADC_VREF_MV * 1000u)))
#define STALL_ILIM_IDC        IBUS_IDC_FROM_MA(STALL_ILIM_MA)

/** PA5 -> ADC_IN4（原例程 VR/调速电位器脚；与 OPA2_OUT 同脚时仅作备用或勿接外设） */
#define VR_CHANNEL                  ADC_Channel_4
#define VR_RANK                     (2)

/** PA15: host PWM command — TIM13_CH1 (per pin mux table: AF6) */
#define INPWM_PORT                  GPIOA
#define INPWM_PIN                   GPIO_Pin_15
#define INPWM_PIN_SOURCE            GPIO_PinSource15
#define INPWM_PIN_AF                GPIO_AF_6

/** PA15 上 TIM13_CH1 的 AF 号：与数据手册「PA15 复用功能表」一致。无捕获时可试 GPIO_AF_0～GPIO_AF_7。 */
#ifndef HOST_PWM_IC_PIN_AF
#define HOST_PWM_IC_PIN_AF          INPWM_PIN_AF
#endif

/**
 * 0 = 官方 PWMI（CH1+CH2 + 从模式 Reset on TI1FP1）
 * 1 = 仅 CH1 双沿捕获 + 软件算周期/高电平（不依赖 CC2/PWMI，TIM13 无反应时优先试）
 * 2 = CH1 升降沿交替捕获（参考你的新方案：rise->fall 算高电平，rise->rise 算周期）
 */
#ifndef HOST_PWM_IC_CAP_MODE
#define HOST_PWM_IC_CAP_MODE        1
#endif

/** 仅 CAP_MODE==0 时有效：CH1 有效沿，与发射极 PWM 极性一致即可 */
#ifndef HOST_PWM_IC_PWMI_CH1_POLARITY
#define HOST_PWM_IC_PWMI_CH1_POLARITY  TIM_ICPolarity_Falling
#endif

/** TIM13 输入捕获分段计数频率(Hz)：1~13kHz 用 4MHz，14~20kHz 用 6MHz。 */
#ifndef HOST_PWM_IC_CNT_HZ_LOW
#define HOST_PWM_IC_CNT_HZ_LOW      4000000u
#endif
#ifndef HOST_PWM_IC_CNT_HZ_HIGH
#define HOST_PWM_IC_CNT_HZ_HIGH     6000000u
#endif
/** 兼容旧代码：默认初始档位(上电先用低段=4MHz)。 */
#ifndef HOST_PWM_IC_CNT_HZ
#define HOST_PWM_IC_CNT_HZ          HOST_PWM_IC_CNT_HZ_LOW
#endif

/* Host PWM/Hall anti-contention tuning version: baseline=1.0, this patch=1.2 */
#ifndef HOST_PWM_TUNE_VER
#define HOST_PWM_TUNE_VER           120u
#endif

/* 14~20kHz high-frequency segment (1~13kHz as base segment). */
#ifndef HOST_PWM_HIGHFREQ_MIN_HZ
#define HOST_PWM_HIGHFREQ_MIN_HZ    14000u
#endif
#ifndef HOST_PWM_HIGHFREQ_MAX_HZ
#define HOST_PWM_HIGHFREQ_MAX_HZ    20000u
#endif
#ifndef HOST_PWM_HIGHFREQ_EXIT_HZ
#define HOST_PWM_HIGHFREQ_EXIT_HZ   13000u
#endif
/* 采集有效频率窗口（用于剔除切档/毛刺产生的假值）。 */
#ifndef HOST_PWM_VALID_MIN_HZ
#define HOST_PWM_VALID_MIN_HZ       500u
#endif
#ifndef HOST_PWM_VALID_MAX_HZ
#define HOST_PWM_VALID_MAX_HZ       25000u
#endif
/**
 * PA15 / TIM13_CH1（主机 PWM 捕获）GPIO_Mode 轮试：改 0~4 后整工程重编译。
 * 与 GPIO_PinAFConfig 同时使用；勿用 GPIO_Mode_AIN / Out_PP / Out_OD。
 * 0=FLOATING  1=IPU  2=IPD  3=AF_OD  4=AF_PP
 * 说明：AF_PP 在不少板上 TI1 无有效输入；建议 CAP_MODE=1 时先试 0 或 1。
 * 若需完全自定义：在 board.h 里 #define HOST_PWM_IC_GPIO_MODE GPIO_Mode_xxx（覆盖 SELECT）。
 */
#ifndef HOST_PWM_IC_GPIO_MODE_SELECT
#define HOST_PWM_IC_GPIO_MODE_SELECT    0
#endif

/* PB1 二选一（改宏后需重新编译）：
 *   PB1_FUNCTION_MODE = 0 → PB1 = USART1_TX(AF7)，printf 串口打印
 *   PB1_FUNCTION_MODE = 1 → PB1 = FG 频率输出(GPIO)，无串口 */
#ifndef PB1_FUNCTION_MODE
#define PB1_FUNCTION_MODE           0
#endif
#define DBG_UART                    USART1
#define DBG_UART_CLK                RCC_APB1Periph_USART1
#define DBG_UART_TX_PORT            GPIOB
#define DBG_UART_TX_PIN             GPIO_Pin_1
#define DBG_UART_TX_PIN_SOURCE      GPIO_PinSource1
#define DBG_UART_TX_AF              GPIO_AF_7

/**
 * PB1: FG（软件翻转）或与 USART1_TX(AF7) 复用二选一，见 PB1_FUNCTION_MODE。
 * 手册复用：AF0=TIM2_CH4，AF3=TIM14_CH1，AF6=USART1_RX，AF7=USART1_TX。
 * 固件：GPIO_AF_0 脱离 USART；Drv_Hall_Init 内关闭 TIM2_CC4。
 *
 * 与只串 R7 的 FG 线配合（原理图常见：PB1 — R7 — 对外 FG）：
 * - 默认 FG_USE_PUSH_PULL_OUTPUT=1：MCU 推挽 0/3.3V，R7 作限流/阻抗匹配，FG 网络上不必再上拉即可量到高电平。
 *   R7 常用 330Ω～1kΩ；若对端要求灌电流 ≤1mA，核算 (Vdrive-Vol)/R7。
 * - 若外设必须 5V 逻辑/开漏总线：FG_USE_PUSH_PULL_OUTPUT=0，且须在 FG 节点对 5V 加 4.7k～10k 上拉（仅 R7 无上拉时开漏高电平会接近 0V）。
 *
 * 万用表直流档测 FG：读的是近似平均电压（与转速、表型、探头位置有关），不是峰值。
 * 与竞品差 0.1～0.3V 常见原因：VDDA/VOH、R7 阻值、是否在 MCU 脚或连接器后测量；软件 Bresenham 在匀速下占空比接近 50%。
 * 核对波形请用示波器看高电平幅值与占空比。PB1 使用 High speed 以略提高边沿与 VOH。
 */
#define FG_OUT_PORT                 GPIOB
#define FG_OUT_PIN                  GPIO_Pin_1
#define FG_OUT_PIN_SOURCE           GPIO_PinSource1
#define FG_OUT_GPIO_AF              GPIO_AF_0   /* 与 TIM2_CH4 同 AF 号，CC4 必须保持关闭 */
#ifndef FG_USE_PUSH_PULL_OUTPUT
#define FG_USE_PUSH_PULL_OUTPUT     1u          /* 0=开漏+须 DCR；1=推挽 3.3V 方波 */
#endif

#define ADC_GPIO_CLK               (RCC_AHBENR_GPIOA_Msk | RCC_AHBENR_GPIOB_Msk)
#define VR_PORT                     GPIOA
#define VR_PIN                      GPIO_Pin_5
#define VBUS_PORT                   GPIOA
#define VBUS_PIN                    GPIO_Pin_9
#define ISUM_PORT                   GPIOB
#define ISUM_PIN                    GPIO_Pin_0

/** NTC -> PA2 (optional, not in scan sequence yet) */
#define NTC_PORT                    GPIOA
#define NTC_PIN                     GPIO_Pin_2

/* NTC ADC: PA2 -> ADC_IN1 (per MM32SPIN0230 pin mux table) */
#define NTC_CHANNEL                 ADC_Channel_1
#define NTC_RANK                    (3)

/** COMP: not used on this board (PB0 = ADC_IN5 / OPA1_OUT on datasheet) */
#define COMP_NUMBER                 COMP1
#define COMP_NON_INVERTING          COMP_NonInvertingInput_IO3
#define COMP_INVERTING              COMP_InvertingInput_IO3
#define COMP_CRV_VOLTAGE_SELECT     200
#define COMP_GPIO_CLK               (RCC_AHBENR_GPIOB_Msk)
#define COMP_INP_PORT               GPIOB
#define COMP_INP_PIN                GPIO_Pin_0

/** OPAMP: OPA2 only (IBUS); OPA1 pins not used — PB0 is ADC */
#define OPAMP_GPIO_CLK              (RCC_AHBENR_GPIOA_Msk)
#define OPAMP2_INM_PORT             GPIOA
#define OPAMP2_INM_PIN              GPIO_Pin_4
#define OPAMP2_INP_PORT             GPIOA
#define OPAMP2_INP_PIN              GPIO_Pin_3
#define OPAMP2_OUT_PORT             GPIOA
#define OPAMP2_OUT_PIN            	GPIO_Pin_5


/** HALL interface */
#define HALL_GPIO_CLK           	(RCC_AHBENR_GPIOA_Msk|RCC_AHBENR_GPIOB_Msk)

#define HALLU_PORT                  GPIOA
#define HALLU_PIN                   GPIO_Pin_11
#define HALLV_PORT                  GPIOA
#define HALLV_PIN                   GPIO_Pin_8
#define HALLW_PORT                  GPIOB
#define HALLW_PIN                   GPIO_Pin_2

#define HALLU_PIN_AF              	GPIO_AF_6
#define HALLV_PIN_AF              	GPIO_AF_0
#define HALLW_PIN_AF              	GPIO_AF_0

#define HALLU_PIN_SOURCE            GPIO_PinSource11
#define HALLV_PIN_SOURCE            GPIO_PinSource8
#define HALLW_PIN_SOURCE            GPIO_PinSource2

///** LED interface */
//#define LED_RCC_CLOCKGPIO           (RCC_AHBENR_GPIOB_Msk)

//#define LED1_PORT                   GPIOB
//#define LED1_PIN         	           GPIO_Pin_9

//#define LED1_ON()                   LED1_PORT->BRR = LED1_PIN
//#define LED1_OFF()                  LED1_PORT->BSRR = LED1_PIN
//#define LED1_TOGGLE()               LED1_PORT->ODR ^= LED1_PIN


/**
 * PWM — TIM1 三相互补，与 drv_pwm.c 中 TIM_OC1/OC2/OC3 一致。
 * MM32SPIN0230 引脚复用（PB4~PB9 行）：AF0 上为 TIM1_CHx / TIM1_CHxN，本板接线如下时六路均为 AF0。
 * 若改 PCB 走线到别脚，请改 PORT/PIN/SOURCE，并对照手册改 *_PIN_AF（同一脚不同 AF 对应不同 TIM1 通道）。
 *
 * 引脚     AF0 复用              本工程
 * PB9      TIM1_CH1   (U 上桥)   BLDC1_UH
 * PB8      TIM1_CH1N  (U 下桥)   BLDC1_UL
 * PB7      TIM1_CH2   (V 上桥)   BLDC1_VH
 * PB6      TIM1_CH2N  (V 下桥)   BLDC1_VL
 * PB5      TIM1_CH3   (W 上桥)   BLDC1_WH
 * PB4      TIM1_CH3N  (W 下桥)   BLDC1_WL
 *
 * 拓扑：TIM1 每相一对互补输出（CHx / CHxN），对应半桥上管/下管两只开关管；与驱动 IC
 * 是否叫「高边驱动」无关——半桥芯片上仍有 HO(高侧) / LO(低侧) 两路去栅极。
 * 若六路 MCU 输出误接成「都进高侧驱动输入」则短路风险大，应 CHx→上管、CHxN→下管。
 * 若低侧驱动输入为低有效，可把下面 BLDC_PWM_OCN_LOW_ACTIVE 置 1 试。
 */
#ifndef BLDC_PWM_OCN_LOW_ACTIVE
#define BLDC_PWM_OCN_LOW_ACTIVE  0
#endif

#define BLDC1_GPIO_CLK               (RCC_AHBENR_GPIOA_Msk | RCC_AHBENR_GPIOB_Msk)

#define BLDC1_UH_PORT                GPIOB
#define BLDC1_UH_PIN                 GPIO_Pin_9
#define BLDC1_UL_PORT                GPIOB
#define BLDC1_UL_PIN                 GPIO_Pin_8

#define BLDC1_VH_PORT                GPIOB
#define BLDC1_VH_PIN                 GPIO_Pin_7
#define BLDC1_VL_PORT                GPIOB
#define BLDC1_VL_PIN                 GPIO_Pin_6

#define BLDC1_WH_PORT                GPIOB
#define BLDC1_WH_PIN                 GPIO_Pin_5
#define BLDC1_WL_PORT                GPIOB
#define BLDC1_WL_PIN                 GPIO_Pin_4

#define BLDC1_UH_PIN_SRC             GPIO_PinSource9
#define BLDC1_UL_PIN_SRC             GPIO_PinSource8
#define BLDC1_VH_PIN_SRC             GPIO_PinSource7
#define BLDC1_VL_PIN_SRC             GPIO_PinSource6
#define BLDC1_WH_PIN_SRC             GPIO_PinSource5
#define BLDC1_WL_PIN_SRC             GPIO_PinSource4

#define BLDC1_UH_PIN_AF              GPIO_AF_0
#define BLDC1_UL_PIN_AF              GPIO_AF_0
#define BLDC1_VH_PIN_AF              GPIO_AF_0
#define BLDC1_VL_PIN_AF              GPIO_AF_0
#define BLDC1_WH_PIN_AF              GPIO_AF_0
#define BLDC1_WL_PIN_AF              GPIO_AF_0




/**
 * @addtogroup MM32_Hardware_Driver_Layer
 * @{
 */

/**
 * @addtogroup Bsp
 * @{
 */


extern void Bsp_Gpio_Init(void);
extern void Peripheral_Init(void);
extern void Bsp_HostPwm_Uart_Init(void);
/* 调试串口初始化：仅打开 USART1_TX 单线输出用于 printf */
void Bsp_DebugUart_Init(void);
/** TIM2 霍尔有效换相边沿调用；停转超时请调 Bsp_Fg_Stop */
extern void Bsp_Fg_OnValidHallEdge(void);
extern void Bsp_Fg_Stop(void);

/** Host PWM pulse high time [us], TIM13 IC on PA15 */
extern volatile uint16_t HostPwm_PulseUs;
/** Host PWM period [us], TIM13 IC on PA15 (valid when HostPwm_PeriodUs in range) */
extern volatile uint16_t HostPwm_PeriodUs;
/** Host PWM high time [us] */
extern volatile uint16_t HostPwm_HighUs;
/** Host PWM duty in permille (0..1000) */
extern volatile uint16_t HostPwm_DutyPermil;
/** Last update timestamp [ms] from SysTick */
extern volatile uint32_t HostPwm_LastUpdateMs;
/** Host PWM capture valid (0=not ready; 1=got stable period+pw then duty) */
extern volatile uint8_t HostPwm_Valid;
/** 调试：main 每 1ms 更新，用于核对“规格 94% 停”与 MCU 内 d(‰)、是否 run_en、边沿是否超时 */
extern volatile uint16_t g_DbgHostPwmD;
extern volatile uint16_t g_DbgHostPwmPer;
extern volatile uint8_t g_DbgRunEn;
extern volatile uint32_t g_DbgHostPwmAgeMs;
/** d×2、df×2 封顶 1000‰，与串口打印一致 */
extern volatile uint16_t g_DbgDutyDbl;
extern volatile uint16_t g_DbgDutyFiltDbl;
/** 主机 PWM 占空在此区间视为“低速指令”：放宽无霍尔堵转与 MotorBlock 累计 */
#define HOST_PWM_LOWCMD_MIN_PERMIL  40u
#define HOST_PWM_LOWCMD_MAX_PERMIL  500u
/** TIM13 测得的周期上限(us)。低频模式建议放宽到 500000us(≈2Hz)。 */
#ifndef HOST_PWM_IC_MAX_PERIOD_US
#define HOST_PWM_IC_MAX_PERIOD_US  500000u
#endif
/** 主机PWM丢失判定窗口(ms)：需明显大于最慢PWM周期，避免低频被误判丢失。 */
#ifndef HOST_PWM_SIGNAL_TIMEOUT_MS
#define HOST_PWM_SIGNAL_TIMEOUT_MS  800u
#endif
/** 无规律跳变判无效：连续命中 N ms 后按无效输入处理(停机) */
#ifndef HOST_PWM_INVALID_GLITCH_HOLD_MS
#define HOST_PWM_INVALID_GLITCH_HOLD_MS  2u
#endif
/** 周期跳变比例阈值(%)：例如 170 表示 p_max/p_min >= 1.70 视为明显跳变 */
#ifndef HOST_PWM_INVALID_PERIOD_RATIO_PCT
#define HOST_PWM_INVALID_PERIOD_RATIO_PCT 170u
#endif
/** 与周期跳变同时出现时，占空突变阈值(‰) */
#ifndef HOST_PWM_INVALID_DUTY_JUMP_PERMIL
#define HOST_PWM_INVALID_DUTY_JUMP_PERMIL 220u
#endif
/** 占空“硬跳变”阈值(‰)：单独命中也判为无效 */
#ifndef HOST_PWM_INVALID_DUTY_HARD_JUMP_PERMIL
#define HOST_PWM_INVALID_DUTY_HARD_JUMP_PERMIL 420u
#endif
/** 因异常值(drop=1)停机后，连续有效样本达到该值允许恢复开机 */
#ifndef HOST_PWM_RECOVER_VALID_HOLD_MS
#define HOST_PWM_RECOVER_VALID_HOLD_MS  8u
#endif
/**
  * @}
*/

/**
  * @}
*/


#endif
