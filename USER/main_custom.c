/**
 * @file     main_custom.c
 * @author   Motor TEAM
 * @brief    This file provides the main functions and test samples.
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
#define _MAIN_C_

/** Files includes */
#include <stdio.h>
#include <stdint.h>
#include "main.h"
#include "drv_inc.h"
#include "board.h"
#include "hallhandle.h"
#include "bldc_drv.h"
#include "user_function.h"
#include "Diagnose.h"
#include "pi_controller.h"
#include "state_machine.h"
#include "systick.h"
#include "tim13_pwm_inputcapture.h"

/* CurZero is used to compute Idc = raw - CurZero */
extern uint16_t CurZero;
extern MovingAvgData IdcFdk;
extern volatile uint32_t g_LastHallEdgeMs;
extern volatile uint16_t HostPwm_DutyPermil;
extern volatile uint16_t HostPwm_PeriodUs;
extern volatile uint32_t HostPwm_LastUpdateMs;

/* 无串口时可在 Keil Watch 里看：MCU 算出的占空(‰)、周期(us)、run_en、距上次捕获边沿(ms) */
volatile uint16_t g_DbgHostPwmD;
volatile uint16_t g_DbgHostPwmPer;
volatile uint8_t  g_DbgRunEn;
volatile uint32_t g_DbgHostPwmAgeMs;
/** 经限速+低通后的占空(‰)，用于 RP 与堵转判断；抑制 TIM13 周期测错导致的 d 瞬变 */
volatile uint16_t g_DbgDutyFilt;
volatile uint16_t g_DbgDutyDbl;
volatile uint16_t g_DbgDutyFiltDbl;
volatile uint8_t  g_DbgStallRetry;
volatile uint8_t  g_DbgStallHolding;
volatile uint8_t  g_DbgStallNoHallWindows;
volatile uint8_t  g_DbgStallEnable;
volatile uint8_t  g_DbgInHighFreqSeg;
volatile uint16_t g_DbgStallNoHallMs;
volatile uint32_t g_DbgRunRawPermil;
volatile uint32_t g_DbgRunDFiltPermil;
volatile uint16_t g_DbgRawDutyPermil;
volatile uint8_t  g_DbgScaleX2Mode;
volatile uint8_t  g_DbgRunDropReason; /* 1=timeout/invalid,2=stop95,3=stop6 */
volatile uint16_t g_DbgMotorDutyPermil; /* 实际传给电机映射链路的占空(‰) */

/* 方波 1~20kHz；门限宏为真实占空‰。MOTOR_DOUBLE=1 时启停用 (d 或 df)×2（不封顶）再比，与 d2/df2 同语义 */
#ifndef HOST_PWM_STOP_LOW_PERMIL
#define HOST_PWM_STOP_LOW_PERMIL    60u   /* ≤6% Stop */
#endif
/* 恒 650rpm 段下限（‰）：默认 70=7%；与 ≤6% 停、≥10% 启无关。若 6%~7% 减速易失步可改为 61 */
#ifndef HOST_PWM_FLAT650_MIN_PERMIL
#define HOST_PWM_FLAT650_MIN_PERMIL  62u
#endif
#ifndef HOST_PWM_START_PERMIL
#define HOST_PWM_START_PERMIL       100u  /* ≥10% Start */
#endif
#ifndef HOST_PWM_FULL_SPEED_PERMIL
#define HOST_PWM_FULL_SPEED_PERMIL   900u  /* ≥90% Full speed */
#endif
#ifndef HOST_PWM_MOTOR_COMP_HIGHFREQ_MIN_HZ
#define HOST_PWM_MOTOR_COMP_HIGHFREQ_MIN_HZ  18000u
#endif
#ifndef HOST_PWM_MOTOR_COMP_HIGHFREQ_PERMIL
#define HOST_PWM_MOTOR_COMP_HIGHFREQ_PERMIL  4u   /* 0.4% */
#endif
#ifndef HOST_PWM_STOP_HIGH_PERMIL
#define HOST_PWM_STOP_HIGH_PERMIL    950u  /* ≥95% Stop */
#endif
#ifndef HOST_PWM_STOP95_COMP_FLOOR_PERMIL
#define HOST_PWM_STOP95_COMP_FLOOR_PERMIL  940u  /* 读到 94% 时，判停口临时补到 95% */
#endif
#ifndef HOST_PWM_RPM_MAX
#define HOST_PWM_RPM_MAX            3500u
#endif
/* 主机 PWM 映射出的转速设定整体微调（%），经速度环等效略提高驱动占空；0 关闭 */
#ifndef HOST_PWM_RPM_SETPOINT_GAIN_PCT
#define HOST_PWM_RPM_SETPOINT_GAIN_PCT  2u
#endif

/* 捕获抖动：周期误判会使 d=pw/per 瞬变(如 830→412)，限速+滤波后作控制量 */
#ifndef HOST_PWM_DUTY_MAX_STEP_PER_MS
#define HOST_PWM_DUTY_MAX_STEP_PER_MS  40u
#endif
/* 启停判定口径自动切换：
 * - 捕获周期较大（常见约 200us）时，d 往往约为真实占空一半，阈值用 thr_*（等效×2）
 * - 捕获周期较小（常见约 100us）时，d 已接近真实占空，阈值直接用 d/raw_d
 */
#ifndef HOST_PWM_SCALE_SWITCH_PERIOD_US
#define HOST_PWM_SCALE_SWITCH_PERIOD_US 150u
#endif

/* 去抖：启动/≤6%停/≥95%停 */
#ifndef HOST_RUN_START_HOLD_MS
#define HOST_RUN_START_HOLD_MS  50u
#endif
#ifndef HOST_RUN_STOP6_HOLD_MS
#define HOST_RUN_STOP6_HOLD_MS  30u
#endif
#ifndef HOST_RUN_STOP95_HOLD_MS
#define HOST_RUN_STOP95_HOLD_MS 20u
#endif
/* 信号失效去抖：连续判坏达到该毫秒数才执行 timeout/invalid 停机。 */
#ifndef HOST_PWM_INVALID_HOLD_MS
#define HOST_PWM_INVALID_HOLD_MS  20u
#endif
/* 1：历史兼容(捕获曾约为真实一半)转速用 df×2。TIM13 已线性 0~1000‰ 时保持 0：是多少用多少 */
#ifndef HOST_PWM_MOTOR_DUTY_DOUBLE
#define HOST_PWM_MOTOR_DUTY_DOUBLE  0
#endif

#define HostPwm_ScaleDutyX2Cap(x) \
    ((uint16_t)(((uint32_t)(x) * 2u > 1000u) ? 1000u : ((uint32_t)(x) * 2u)))

#if HOST_PWM_MOTOR_DUTY_DOUBLE
#define HostPwm_RealPermilFromCapture(x)  HostPwm_ScaleDutyX2Cap(x)
/* 启停与 60/100/950‰ 比较：用 uint32 未封顶×2，避免 483→966 应停却被当成 483<950 */
#define HostPwm_ThresholdPermil_u32(x)    ((uint32_t)(uint16_t)(x) * 2u)
#else
#define HostPwm_RealPermilFromCapture(x)  (x)
#define HostPwm_ThresholdPermil_u32(x)    ((uint32_t)(uint16_t)(x))
#endif

/* ---------- 堵转保护参数（按需求） ---------- */
#define STALL_NO_HALL_MS        3000u
#define STALL_NO_HALL_MS_LOWDC  8000u  /* 低占空/低转速霍尔周期长，3s 易误判 */
#define STALL_OFF_MS            5000u
#define STALL_RETRY_MAX         5u
#define STALL_HALL_TIMEOUT_MIN_RP_ACT      300u
#define STALL_HALL_TIMEOUT_MIN_IDC_ABS     600u
#define STALL_HALL_TIMEOUT_WINDOWS_REQ     3u
#define STALL_HALL_TIMEOUT_HF_MULT         3u
#ifndef STALL_BYPASS_ON_EXTERNAL_PWM
#define STALL_BYPASS_ON_EXTERNAL_PWM       1u
#endif
#ifndef STALL_LOCK_AFTER_RETRY
#define STALL_LOCK_AFTER_RETRY             1u
#endif

static void StallProtect_1msTask(void)
{
    static uint8_t  stall_retry;
    static uint8_t  stall_holding;
    static uint32_t stall_until_ms;
    static uint8_t  no_hall_windows;

    uint32_t now = Get_Systick_Cnt();
    uint16_t duty_now = g_DbgDutyFilt;
    uint32_t host_pwm_hz = 0u;
    int16_t  idc_avg = IdcFdk.Out;
    uint16_t idc_abs = (idc_avg < 0) ? (uint16_t)(-(int32_t)idc_avg) : (uint16_t)idc_avg;
    uint8_t  in_hf_seg;
    uint8_t  hall_timeout_enable;

#if (BLDC_USE_INTERNAL_ADREF == 0) && (STALL_BYPASS_ON_EXTERNAL_PWM != 0u)
    /* 外部PWM模式先旁路 StallProtect，避免高频抢占导致“假堵转->停5秒像启停”。 */
    g_DbgStallRetry = stall_retry;
    g_DbgStallHolding = stall_holding;
    g_DbgStallNoHallWindows = no_hall_windows;
    g_DbgStallEnable = 0u;
    g_DbgInHighFreqSeg = 0u;
    g_DbgStallNoHallMs = 0u;
    (void)now;
    (void)duty_now;
    (void)host_pwm_hz;
    (void)idc_avg;
    (void)idc_abs;
    (void)in_hf_seg;
    (void)hall_timeout_enable;
    return;
#endif

    /* 断电才能恢复：LockedFlag 置位后一直停机 */
    if (FAULT.bit.LockedFlag) {
        Stop_Motor();
        return;
    }

    /* 处于“停输出5秒”窗口 */
    if (stall_holding) {
        Stop_Motor();
        if ((int32_t)(now - stall_until_ms) >= 0) {
            stall_holding = 0u;

            /* 清掉过流等瞬态标志，允许重新启动 */
            FAULT.bit.OverIBUSFlag = 0u;
            g_OcpTripValid = 0u;

            /* 重新初始化控制量，然后重新使能PWM输出 */
            Init_Parameter();
            /* 若仍欠压/过压/锁死/刹车，则禁止重启输出 */
            if (FAULT.bit.UnderVBUSFlag || FAULT.bit.OverVBUSFlag || FAULT.bit.LockedFlag || FAULT.bit.BrakeFlag) {
                Stop_Motor();
                return;
            }
            TIM_CtrlPWMOutputs(TIM1, ENABLE);

            g_LastHallEdgeMs = now;
        }
        return;
    }

    if (HostPwm_PeriodUs != 0u) {
        host_pwm_hz = 1000000u / (uint32_t)HostPwm_PeriodUs;
    }
    in_hf_seg = (host_pwm_hz >= HOST_PWM_HIGHFREQ_MIN_HZ && host_pwm_hz <= HOST_PWM_HIGHFREQ_MAX_HZ) ? 1u : 0u;

    /* 条件化：只有“正在运行 + 给定较高 + 输入有效 + 电流达到负载区”才允许累计无霍尔堵转 */
    hall_timeout_enable = (uint8_t)((g_DbgRunEn != 0u)
                                 && (RPValue.Act >= STALL_HALL_TIMEOUT_MIN_RP_ACT)
                                 && (HostPwm_Valid != 0u)
                                 && (idc_abs >= STALL_HALL_TIMEOUT_MIN_IDC_ABS));
    g_DbgStallEnable = hall_timeout_enable;
    g_DbgInHighFreqSeg = in_hf_seg;
    if (hall_timeout_enable == 0u) {
        no_hall_windows = 0u;
        return;
    }

    /* 过欠压/过流/刹车/霍尔/过温等已主动关管时，无霍尔是正常现象；若仍按“无霍尔堵转”累计，
     * 每轮约 STALL_NO_HALL_MS + STALL_OFF_MS（如 3s+5s），STALL_RETRY_MAX 次后 LockedFlag，
     * 时间尺度约 30~40s，与“停很久再恢复额定也不转、需断电”一致。 */
    if (FAULT.bit.OverVBUSFlag || FAULT.bit.UnderVBUSFlag
        || FAULT.bit.OverIBUSFlag || FAULT.bit.BrakeFlag
        || FAULT.bit.HallFlag || FAULT.bit.OverTempFlag) {
        no_hall_windows = 0u;
        return;
    }

    /* 低速 PWM 指令(约 4%~50%)：禁用“无霍尔超时→停5s→Init”易误判成重启 */
#if (BLDC_USE_INTERNAL_ADREF == 0)
    if (HostPwm_PeriodUs != 0u
        && duty_now >= HOST_PWM_LOWCMD_MIN_PERMIL
        && duty_now <= HOST_PWM_LOWCMD_MAX_PERMIL) {
        no_hall_windows = 0u;
        return;
    }
#endif

    /* 无霍尔沿超时：低速指令时霍尔间隔长，放宽避免误判 */
    {
        uint32_t no_hall_ms = STALL_NO_HALL_MS;
#if (BLDC_USE_INTERNAL_ADREF == 0)
        if (duty_now <= 350u && duty_now >= 70u) {
#else
        if (HostPwm_DutyPermil <= 350u && HostPwm_DutyPermil >= 70u) {
#endif
            no_hall_ms = STALL_NO_HALL_MS_LOWDC;
        }
        /* 16~20kHz 段：Hall 易受抢占，放宽无霍尔窗口防误判 */
        if (in_hf_seg != 0u) {
            no_hall_ms *= STALL_HALL_TIMEOUT_HF_MULT;
        }
        g_DbgStallNoHallMs = (uint16_t)((no_hall_ms > 0xFFFFu) ? 0xFFFFu : no_hall_ms);
        if (g_LastHallEdgeMs != 0u && (now - g_LastHallEdgeMs) >= no_hall_ms) {
            if (no_hall_windows < 0xFFu) {
                no_hall_windows++;
            }
            if (no_hall_windows < STALL_HALL_TIMEOUT_WINDOWS_REQ) {
                return;
            }
            no_hall_windows = 0u;

            /* 高频段优先容错：先停5秒再试，不累计永久锁死次数 */
            if (in_hf_seg == 0u) {
                stall_retry++;
            }
            Stop_Motor();

            if (stall_retry >= STALL_RETRY_MAX) {
#if (STALL_LOCK_AFTER_RETRY != 0u)
                /* 可选：达到重试上限后锁死，需断电恢复 */
                FAULT.bit.LockedFlag = 1u;
                return;
#else
                /* 不永久锁死：保留重试停机循环，不置 LockedFlag */
#endif
            }

            stall_holding  = 1u;
            stall_until_ms = now + STALL_OFF_MS;
        } else {
            no_hall_windows = 0u;
        }
    }
    g_DbgStallRetry = stall_retry;
    g_DbgStallHolding = stall_holding;
    g_DbgStallNoHallWindows = no_hall_windows;
}

/*
 * ========== 试机：只改下面几行 ==========
 *
 * 【速度给定】二选一：
 *   #define BLDC_USE_INTERNAL_ADREF  1   内部固定 ADRef（不调主机 PWM）
 *   #define BLDC_USE_INTERNAL_ADREF  0   用 PA15 脉宽 -> ADRef
 *
 * 【内部给定时】改数值（须 >300，堵转先小后大：500 / 700 / 900 / 1200）：
 *   #define BLDC_INTERNAL_ADREF      500u
 */
#ifndef BLDC_USE_INTERNAL_ADREF
#define BLDC_USE_INTERNAL_ADREF  0
#endif
#ifndef BLDC_INTERNAL_ADREF
#define BLDC_INTERNAL_ADREF      2650u
#endif

#if (BLDC_USE_INTERNAL_ADREF == 0)
static uint16_t HostRpm_ApplySetpointGain(uint16_t rpm)
{
    if (rpm == 0u || HOST_PWM_RPM_SETPOINT_GAIN_PCT == 0u) {
        return rpm;
    }
    {
        uint32_t v = (uint32_t)rpm * (100u + HOST_PWM_RPM_SETPOINT_GAIN_PCT) / 100u;
        if (v > (uint32_t)HOST_PWM_RPM_MAX) {
            v = (uint32_t)HOST_PWM_RPM_MAX;
        }
        return (uint16_t)v;
    }
}

static uint16_t HostDutyPermil_ToRpm(uint16_t d)
{
    /* Table from spec, duty in %:
       20->650, 28->990, 30->1070, 36->1320, 40->1490, 44->1660,
       50->1920, 52->2000, 60->2320
       Convert to permille and do linear interpolation.
     */
    static const uint16_t x_perm[9] = {200, 280, 300, 360, 400, 440, 500, 520, 600};
    static const uint16_t y_rpm[9]  = {650, 990, 1070, 1320, 1490, 1660, 1920, 2000, 2320};

    if (d <= x_perm[0]) return y_rpm[0];
    if (d >= x_perm[8]) return y_rpm[8];

    for (uint8_t i = 0; i < 8; i++) {
        uint16_t x0 = x_perm[i], x1 = x_perm[i + 1];
        if (d >= x0 && d <= x1) {
            uint16_t y0 = y_rpm[i], y1 = y_rpm[i + 1];
            uint32_t num = (uint32_t)(d - x0) * (uint32_t)(y1 - y0);
            uint32_t den = (uint32_t)(x1 - x0);
            return (uint16_t)(y0 + (uint16_t)(num / den));
        }
    }
    return y_rpm[8];
}
#endif

/* All serial prints removed */
#define SPEED_PRINT_DEBUG  0
#define IBUS_PRINT_DEBUG   0

/**
 * @addtogroup MM32_User_Layer
 * @{
 */

/**
 * @addtogroup User_Main
 * @{
 */
RCC_ClocksTypeDef Test_sys;

int main(void)
{
    Systick_Init(SystemCoreClock / 1000);
    Systick_Delay(20);

    Init_Parameter();

    Bsp_Gpio_Init();
    Peripheral_Init();
    Interrupt_Init();

    /* MOE 由 M1_Stop→Run 时 TIM_CtrlPWMOutputs(ENABLE)，勿在此处强制关断 */

    RCC_GetClocksFreq(&Test_sys);
    ReadHallValue = HALL_JudgeState();
    HALLCheck(ReadHallValue);

    while (1) {
        IWDG_RELOAD_COUNT();

        if (TIMFlag.Delay1ms == 1) {
            TIMFlag.Delay1ms = 0;

#if BLDC_USE_INTERNAL_ADREF
            ADRef = BLDC_INTERNAL_ADREF;
#else
            {
                /* Host PWM: Square 1~20kHz; ≤6% stop, ≥10% start, 10~90% ramp, ≥90% full speed, ≥95% stop */
                static uint8_t  run_en;
                static uint16_t s_duty_filt;
                static uint8_t  s_pwm_was_lost = 1u; /* 上电首帧按当前 raw 对齐 */
                static uint16_t s_run_start_cnt;
                static uint16_t s_run_stop6_cnt;
                static uint16_t s_run_stop95_cnt;
                static uint16_t s_sig_bad_cnt;
                static uint8_t  s_scale_x2_mode;
                static uint8_t  s_prev_run_en;
                static uint16_t s_prev_valid_period;
                static uint16_t s_prev_valid_raw;
                static uint8_t  s_glitch_cnt;
                static uint8_t  s_recover_valid_cnt;
                uint32_t now = Get_Systick_Cnt();

                /* signal timeout: stop */
                if ((now - HostPwm_LastUpdateMs) > HOST_PWM_SIGNAL_TIMEOUT_MS || HostPwm_PeriodUs == 0u || HostPwm_Valid == 0u) {
                    if (s_sig_bad_cnt < 0xFFFFu) {
                        s_sig_bad_cnt++;
                    }
                    if (s_sig_bad_cnt < HOST_PWM_INVALID_HOLD_MS) {
                        goto host_pwm_done;
                    }
                    run_en = 0u;
                    RP.Out = 0;
                    g_DbgRunDropReason = 1u;
                    s_pwm_was_lost = 1u;
                    s_run_start_cnt = 0u;
                    s_run_stop6_cnt = 0u;
                    s_run_stop95_cnt = 0u;
                    s_prev_valid_period = 0u;
                    s_prev_valid_raw = 0u;
                    s_glitch_cnt = 0u;
                    s_recover_valid_cnt = 0u;
                } else {
                    s_sig_bad_cnt = 0u;
                    uint16_t raw_d = HostPwm_DutyPermil;
                    uint16_t per_now = HostPwm_PeriodUs;

                    if (!s_pwm_was_lost && s_prev_valid_period != 0u) {
                        uint32_t d_diff = (raw_d >= s_prev_valid_raw)
                                        ? ((uint32_t)raw_d - (uint32_t)s_prev_valid_raw)
                                        : ((uint32_t)s_prev_valid_raw - (uint32_t)raw_d);
                        uint32_t p_min = (per_now < s_prev_valid_period) ? (uint32_t)per_now : (uint32_t)s_prev_valid_period;
                        uint32_t p_max = (per_now > s_prev_valid_period) ? (uint32_t)per_now : (uint32_t)s_prev_valid_period;
                        uint8_t period_jump = 0u;
                        uint8_t sample_invalid = 0u;

                        if (p_min != 0u) {
                            period_jump = ((p_max * 100u) >= (p_min * (uint32_t)HOST_PWM_INVALID_PERIOD_RATIO_PCT)) ? 1u : 0u;
                        }
                        if (d_diff >= (uint32_t)HOST_PWM_INVALID_DUTY_HARD_JUMP_PERMIL) {
                            sample_invalid = 1u;
                        } else if (period_jump != 0u && d_diff >= (uint32_t)HOST_PWM_INVALID_DUTY_JUMP_PERMIL) {
                            sample_invalid = 1u;
                        }

                        if (sample_invalid != 0u) {
                            if (s_glitch_cnt < 0xFFu) {
                                s_glitch_cnt++;
                            }
                            /* 异常采样仅顶替当前点：用上一拍有效值继续运行 */
                            raw_d = s_prev_valid_raw;
                            per_now = s_prev_valid_period;
                            if (s_glitch_cnt >= HOST_PWM_INVALID_GLITCH_HOLD_MS) {
                                run_en = 0u;
                                RP.Out = 0u;
                                g_DbgRunDropReason = 1u;
                                s_pwm_was_lost = 1u;
                                s_run_start_cnt = 0u;
                                s_run_stop6_cnt = 0u;
                                s_run_stop95_cnt = 0u;
                                s_prev_valid_period = 0u;
                                s_prev_valid_raw = 0u;
                                s_recover_valid_cnt = 0u;
                                goto host_pwm_done;
                            }
                        } else {
                            s_glitch_cnt = 0u;
                        }
                    } else {
                        s_glitch_cnt = 0u;
                    }

                    s_prev_valid_period = per_now;
                    s_prev_valid_raw = raw_d;
                    if (s_recover_valid_cnt < 0xFFu) {
                        s_recover_valid_cnt++;
                    } else {
                        s_recover_valid_cnt = 0u;
                    }

                    if (s_pwm_was_lost) {
                        s_duty_filt = raw_d;
                        s_pwm_was_lost = 0u;
                    } else {
                        int32_t dd = (int32_t)raw_d - (int32_t)s_duty_filt;
                        int32_t mx = (int32_t)HOST_PWM_DUTY_MAX_STEP_PER_MS;
                        if (dd > mx) {
                            raw_d = (uint16_t)(s_duty_filt + (uint16_t)mx);
                        } else if (dd < -mx) {
                            raw_d = (uint16_t)(s_duty_filt - (uint16_t)mx);
                        }
                        s_duty_filt = (uint16_t)(((uint32_t)s_duty_filt * 3u + (uint32_t)raw_d) >> 2u);
                    }
                    g_DbgDutyFilt = s_duty_filt;
                    {
                        uint16_t d = s_duty_filt;
                        uint16_t raw_live = HostPwm_DutyPermil;
                        uint32_t thr_raw = HostPwm_ThresholdPermil_u32(raw_live);
                        uint32_t thr_d   = HostPwm_ThresholdPermil_u32(d);
                        /* 口径切换加滞回，避免单次半频毛刺导致“瞬时切到另一套启停阈值” */
                        {
                            uint32_t p = (uint32_t)HostPwm_PeriodUs;
                            uint32_t th_hi = (uint32_t)HOST_PWM_SCALE_SWITCH_PERIOD_US + 30u;
                            uint32_t th_lo = ((uint32_t)HOST_PWM_SCALE_SWITCH_PERIOD_US > 30u)
                                           ? ((uint32_t)HOST_PWM_SCALE_SWITCH_PERIOD_US - 30u) : 0u;
                            if (s_scale_x2_mode == 0u) {
                                if (p >= th_hi) {
                                    s_scale_x2_mode = 1u;
                                }
                            } else {
                                if (p <= th_lo) {
                                    s_scale_x2_mode = 0u;
                                }
                            }
                        }
                        uint32_t run_raw = (s_scale_x2_mode != 0u) ? thr_raw : (uint32_t)raw_live;
                        uint32_t run_d   = (s_scale_x2_mode != 0u) ? thr_d   : (uint32_t)d;
                        uint32_t run_raw_stop95 = run_raw;
                        uint32_t run_d_stop95   = run_d;
                        g_DbgRunRawPermil = run_raw;
                        g_DbgRunDFiltPermil = run_d;
                        g_DbgRawDutyPermil = raw_live;
                        g_DbgScaleX2Mode = s_scale_x2_mode;

                        if (run_raw_stop95 >= (uint32_t)HOST_PWM_STOP95_COMP_FLOOR_PERMIL
                            && run_raw_stop95 < (uint32_t)HOST_PWM_STOP_HIGH_PERMIL) {
                            run_raw_stop95 += 10u;
                        }
                        if (run_d_stop95 >= (uint32_t)HOST_PWM_STOP95_COMP_FLOOR_PERMIL
                            && run_d_stop95 < (uint32_t)HOST_PWM_STOP_HIGH_PERMIL) {
                            run_d_stop95 += 10u;
                        }

                        /* 停机门限按“物理占空‰(0..1000)”比较；DOUBLE=1 的 ×2 仅用于后面冷启动双通道≥10% 判定。 */
                        /* 高占空停机需“瞬时+滤波”同时满足，避免单次捕获毛刺触发假停机 */
                        if (run_raw_stop95 >= (uint32_t)HOST_PWM_STOP_HIGH_PERMIL
                            && run_d_stop95  >= (uint32_t)HOST_PWM_STOP_HIGH_PERMIL) {
                            s_run_stop95_cnt++;
                            if (s_run_stop95_cnt >= HOST_RUN_STOP95_HOLD_MS) {
                                run_en = 0u;
                                g_DbgRunDropReason = 2u;
                            }
                            s_run_start_cnt = 0u;
                        } else {
                            s_run_stop95_cnt = 0u;
                        }

                        if (run_d <= (uint32_t)HOST_PWM_STOP_LOW_PERMIL) {
                            s_run_stop6_cnt++;
                            if (s_run_stop6_cnt >= HOST_RUN_STOP6_HOLD_MS) {
                                run_en = 0u;
                                g_DbgRunDropReason = 3u;
                            }
                            s_run_start_cnt = 0u;
                        } else {
                            s_run_stop6_cnt = 0u;
                        }

                        /* 冷启动：df、瞬时换算到真实‰ 后同时 ≥10% */
                        if (run_en == 0u) {
                            if (g_DbgRunDropReason == 1u
                                && s_recover_valid_cnt >= HOST_PWM_RECOVER_VALID_HOLD_MS
                                && thr_d >= (uint32_t)HOST_PWM_START_PERMIL
                                && thr_raw >= (uint32_t)HOST_PWM_START_PERMIL) {
                                run_en = 1u;
                                g_DbgRunDropReason = 0u;
                                s_run_start_cnt = 0u;
                            } else {
                                if (thr_d >= (uint32_t)HOST_PWM_START_PERMIL
                                    && thr_raw >= (uint32_t)HOST_PWM_START_PERMIL) {
                                    s_run_start_cnt++;
                                    if (s_run_start_cnt >= HOST_RUN_START_HOLD_MS) {
                                        run_en = 1u;
                                        g_DbgRunDropReason = 0u;
                                        s_run_start_cnt = 0u;
                                    }
                                } else {
                                    s_run_start_cnt = 0u;
                                }
                            }
                        }

                        if (!run_en) {
                            RP.Out = 0;
                            g_DbgMotorDutyPermil = 0u;
                        } else {
                            /* 转速：df×2 封顶（串口 df2），门限用未封顶×2 */
                            uint16_t d_drv = HostPwm_RealPermilFromCapture(d);
                            /* 高频(20kHz附近)对“传给电机”的占空做固定补偿：-0.4% */
                            if (HostPwm_PeriodUs != 0u) {
                                uint32_t hz_local = 1000000u / (uint32_t)HostPwm_PeriodUs;
                                if (hz_local >= HOST_PWM_MOTOR_COMP_HIGHFREQ_MIN_HZ) {
                                    if (d_drv > HOST_PWM_MOTOR_COMP_HIGHFREQ_PERMIL) {
                                        d_drv = (uint16_t)(d_drv - HOST_PWM_MOTOR_COMP_HIGHFREQ_PERMIL);
                                    } else {
                                        d_drv = 0u;
                                    }
                                }
                            }
                            /* 电机侧占空上限：按 90% 封顶，超过部分按 90% 处理 */
                            if (d_drv > HOST_PWM_FULL_SPEED_PERMIL) {
                                d_drv = HOST_PWM_FULL_SPEED_PERMIL;
                            }
                            g_DbgMotorDutyPermil = d_drv;
                            /* 转速映射 */
                            if (d_drv >= HOST_PWM_FULL_SPEED_PERMIL) {
                                RP.Out = HostRpm_ApplySetpointGain((uint16_t)HOST_PWM_RPM_MAX);
                            } else if (d_drv <= HOST_PWM_STOP_LOW_PERMIL) {
                                RP.Out = 0u;
                            } else if (d_drv < HOST_PWM_FLAT650_MIN_PERMIL) {
                                RP.Out = 0u;
                            } else if (d_drv < 200u) {
                                RP.Out = HostRpm_ApplySetpointGain(HostDutyPermil_ToRpm(200u));
                            } else if (d_drv <= 600u) {
                                RP.Out = HostRpm_ApplySetpointGain(HostDutyPermil_ToRpm(d_drv));
                            } else {
                                uint16_t r60 = HostDutyPermil_ToRpm(600u);
                                uint32_t span = (uint32_t)HOST_PWM_FULL_SPEED_PERMIL - 600u;
                                uint16_t raw = (uint16_t)(r60 + ((uint32_t)(d_drv - 600u) * ((uint32_t)HOST_PWM_RPM_MAX - (uint32_t)r60) / span));
                                RP.Out = HostRpm_ApplySetpointGain(raw);
                            }
                        }
                    }
                }

                g_DbgHostPwmD = HostPwm_DutyPermil;
                g_DbgHostPwmPer = HostPwm_PeriodUs;
                g_DbgRunEn = run_en;
                if (s_prev_run_en != run_en && run_en != 0u) {
                    g_DbgRunDropReason = 0u;
                }
                s_prev_run_en = run_en;
                g_DbgHostPwmAgeMs = now - HostPwm_LastUpdateMs;
                {
#if HOST_PWM_MOTOR_DUTY_DOUBLE
                    uint32_t t1 = (uint32_t)HostPwm_DutyPermil * 2u;
                    g_DbgDutyDbl = (t1 > 1000u) ? 1000u : (uint16_t)t1;
                    uint32_t t2 = (uint32_t)g_DbgDutyFilt * 2u;
                    g_DbgDutyFiltDbl = (t2 > 1000u) ? 1000u : (uint16_t)t2;
#else
                    g_DbgDutyDbl = HostPwm_DutyPermil;
                    g_DbgDutyFiltDbl = g_DbgDutyFilt;
#endif
                }

                /* keep legacy variables consistent */
                ADRef = 0;
            }
host_pwm_done:
#endif
            /* If using internal ADRef, CalcNormalization provides RP.Out. If using host PWM, RP.Out already set. */
#if BLDC_USE_INTERNAL_ADREF
            CalcNormalization(ADRef, &RP);
#endif
            RPValue.Dest = RP.Out;
            LoopCmp_Cal(&RPValue);

            s_STATE[eM1_MainState]();
            StallProtect_1msTask();
        }

        if (TIMFlag.Delay200ms == 1) {
            TIMFlag.Delay200ms = 0;
            Diagnose_MotorBlock();
            Diagnose_Temp(g_NtcAdcRawDbg);

#if (PB1_FUNCTION_MODE == 0)
            /* 全量诊断：捕获/启停阈值/故障位/Hall年龄/Stall状态 */
            {
                uint32_t now_ms = Get_Systick_Cnt();
                uint16_t per_us = HostPwm_PeriodUs;
                uint16_t duty_out = g_DbgMotorDutyPermil;
                uint8_t  run_dbg = g_DbgRunEn;
                uint8_t  valid_dbg = HostPwm_Valid;
                uint32_t last_upd = HostPwm_LastUpdateMs;
                uint32_t hall_last = g_LastHallEdgeMs;
                uint32_t host_pwm_hz = 0u;
                uint32_t age_ms = now_ms - last_upd;
                uint32_t hall_age_ms = (hall_last == 0u) ? 0xFFFFFFFFu : (now_ms - hall_last);
                if (per_us != 0u) {
                    host_pwm_hz = 1000000u / (uint32_t)per_us;
                }
                printf("[PWM] F=%luHz PWM_out=%u.%u%% run=%u RPOut=%u RPAct=%u per=%u age=%lu hallAge=%lu valid=%u fault=0x%02X stallEn=%u stRetry=%u stHold=%u stWin=%u stNoHallMs=%u hfSeg=%u raw=%u runRaw=%lu runD=%lu x2=%u drop=%u\r\n",
                       (unsigned long)host_pwm_hz,
                       (unsigned)(duty_out / 10u),
                       (unsigned)(duty_out % 10u),
                       (unsigned)run_dbg,
                       (unsigned)RP.Out,
                       (unsigned)RPValue.Act,
                       (unsigned)per_us,
                       (unsigned long)age_ms,
                       (unsigned long)hall_age_ms,
                       (unsigned)valid_dbg,
                       (unsigned)FAULT.Byte,
                       (unsigned)g_DbgStallEnable,
                       (unsigned)g_DbgStallRetry,
                       (unsigned)g_DbgStallHolding,
                       (unsigned)g_DbgStallNoHallWindows,
                       (unsigned)g_DbgStallNoHallMs,
                       (unsigned)g_DbgInHighFreqSeg,
                       (unsigned)g_DbgRawDutyPermil,
                       (unsigned long)g_DbgRunRawPermil,
                       (unsigned long)g_DbgRunDFiltPermil,
                       (unsigned)g_DbgScaleX2Mode,
                       (unsigned)g_DbgRunDropReason);
            }
#endif
        }
    }
}

/**
  * @}
*/

/**
  * @}
*/
