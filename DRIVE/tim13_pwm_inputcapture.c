/***********************************************************************************************************************
    @file    tim13_pwm_inputcapture.c
    @brief   TIM13 主机 PWM：PA15(AF 可配)。支持官方 PWMI 或 CH1 双沿软件解码；GPIO 先于 TIM 初始化。
  ***********************************************************************************************************************/
#define _TIM13_PWM_INPUTCAPTURE_C_

#include <stdio.h>
#include "tim13_pwm_inputcapture.h"
#include "hal_rcc.h"
#include "hal_gpio.h"
#include "hal_tim.h"
#include "board.h"
#include "systick.h"
#include "parameter.h"

volatile uint32_t TIM13_CC_InterruptFlag;
volatile uint32_t TIM13_CC_Value1;
volatile uint32_t TIM13_CC_Value2;
volatile uint32_t TIM13_DbgIrqEnter;
static uint32_t s_tim13_cnt_hz = HOST_PWM_IC_CNT_HZ;
static uint8_t  s_band_up_cnt;
static uint8_t  s_band_down_cnt;
static uint8_t  s_post_switch_blank;
static uint8_t  s_need_capture_resync;

/* 对“单次跳变毛刺”做门控：需连续多次一致才切换，避免 5kHz 瞬间跳到 2.5kHz。 */
static uint16_t s_last_period_us;
static uint16_t s_last_duty_perm;
static uint16_t s_cand_period_us;
static uint16_t s_cand_duty_perm;
static uint8_t  s_cand_cnt;
static uint8_t  s_hi_duty_drop_cnt;

static uint32_t u32_abs_diff(uint32_t a, uint32_t b)
{
    return (a >= b) ? (a - b) : (b - a);
}

static void Tim13_SetCounterHz(uint32_t hz)
{
    if (hz == 0u) {
        return;
    }
    if (hz == s_tim13_cnt_hz) {
        return;
    }
    s_tim13_cnt_hz = hz;
    TIM13->PSC = (SYSCLK_HSI_60MHz / s_tim13_cnt_hz - 1u);
    TIM13->EGR = TIM_EGR_UG_Msk;
    TIM13->CNT = 0u;
    TIM13_CC_InterruptFlag = 0u;
    s_last_period_us = 0u;
    s_last_duty_perm = 0u;
    s_cand_cnt = 0u;
    s_post_switch_blank = 6u;
    s_need_capture_resync = 1u;
}

static void Tim13_UpdateCounterHzByMeasuredHz(uint32_t host_hz)
{
    /* 只在合理频段内参与分段判断，避免毛刺触发频繁切档 */
    if (host_hz < HOST_PWM_VALID_MIN_HZ || host_hz > HOST_PWM_VALID_MAX_HZ) {
        s_band_up_cnt = 0u;
        s_band_down_cnt = 0u;
        return;
    }

    if (s_tim13_cnt_hz == HOST_PWM_IC_CNT_HZ_LOW) {
        if (host_hz >= HOST_PWM_HIGHFREQ_MIN_HZ && host_hz <= HOST_PWM_HIGHFREQ_MAX_HZ) {
            if (s_band_up_cnt < 0xFFu) {
                s_band_up_cnt++;
            }
            if (s_band_up_cnt >= 6u) {
                Tim13_SetCounterHz(HOST_PWM_IC_CNT_HZ_HIGH);
                s_band_up_cnt = 0u;
                s_band_down_cnt = 0u;
            }
        } else {
            s_band_up_cnt = 0u;
        }
    } else {
        if (host_hz <= HOST_PWM_HIGHFREQ_EXIT_HZ) {
            if (s_band_down_cnt < 0xFFu) {
                s_band_down_cnt++;
            }
            if (s_band_down_cnt >= 6u) {
                Tim13_SetCounterHz(HOST_PWM_IC_CNT_HZ_LOW);
                s_band_up_cnt = 0u;
                s_band_down_cnt = 0u;
            }
        } else {
            s_band_down_cnt = 0u;
        }
    }
}

static uint8_t is_period_alias_ratio(uint32_t now_us, uint32_t last_us)
{
    /* 常见错捕获：周期约变为 1/2 或 2 倍（如 12.8kHz -> 6.4kHz） */
    if (last_us == 0u || now_us == 0u) {
        return 0u;
    }
    if ((now_us >= (last_us * 18u) / 10u && now_us <= (last_us * 22u) / 10u) ||
        (last_us >= (now_us * 18u) / 10u && last_us <= (now_us * 22u) / 10u)) {
        return 1u;
    }
    return 0u;
}

static GPIOMode_TypeDef Tim13HostPwm_PinMode(void)
{
    switch (HOST_PWM_IC_GPIO_MODE_SELECT) {
    case 1:
        return GPIO_Mode_IPU;
    case 2:
        return GPIO_Mode_IPD;
    case 3:
        return GPIO_Mode_AF_OD;
    case 4:
        return GPIO_Mode_AF_PP;
    case 0:
    default:
        return GPIO_Mode_FLOATING;
    }
}

static void HostPwm_ApplyPwmI(uint32_t v1, uint32_t v2)
{
    uint32_t per_us;
    uint32_t high_us;
    uint32_t duty_perm;
    uint32_t hz;

    if (v1 == 0u) {
        return;
    }
    if (v2 > v1) {
        return;
    }

    per_us = (v1 * 1000000u + (s_tim13_cnt_hz / 2u)) / s_tim13_cnt_hz;
    high_us = (v2 * 1000000u + (s_tim13_cnt_hz / 2u)) / s_tim13_cnt_hz;
    if (per_us == 0u || per_us > (uint32_t)HOST_PWM_IC_MAX_PERIOD_US) {
        return;
    }
    if (high_us == 0u || high_us > per_us) {
        return;
    }
    duty_perm = (high_us * 1000u + per_us / 2u) / per_us;
    if (duty_perm > 1000u) {
        duty_perm = 1000u;
    }
    hz = (per_us != 0u) ? (1000000u / per_us) : 0u;
    if (hz < HOST_PWM_VALID_MIN_HZ || hz > HOST_PWM_VALID_MAX_HZ) {
        return;
    }
    Tim13_UpdateCounterHzByMeasuredHz(hz);
    if (s_post_switch_blank != 0u) {
        s_post_switch_blank--;
        return;
    }

    if (s_last_period_us != 0u) {
        /* v1.2: 高占空保护门
         * 在高占空(>90%)附近，若下一帧突然掉到<80%，且频率仍在高频段，优先判为错捕获。
         * 需连续多帧一致才放行，避免“95%后瞬间乱跳”把 run_en 拉乱。
         */
        if (s_last_duty_perm >= 900u
            && duty_perm <= 800u
            && hz >= HOST_PWM_HIGHFREQ_MIN_HZ
            && hz <= HOST_PWM_HIGHFREQ_MAX_HZ) {
            if (s_hi_duty_drop_cnt < 0xFFu) {
                s_hi_duty_drop_cnt++;
            }
            if (s_hi_duty_drop_cnt < 5u) {
                return;
            }
        } else {
            s_hi_duty_drop_cnt = 0u;
        }

        uint32_t p_jump = u32_abs_diff(per_us, s_last_period_us);
        uint32_t d_jump = u32_abs_diff(duty_perm, s_last_duty_perm);
        uint32_t p_thr;
        uint8_t  cand_need;
        uint8_t  is_alias = is_period_alias_ratio(per_us, s_last_period_us);

        if (hz >= HOST_PWM_HIGHFREQ_MIN_HZ && hz <= HOST_PWM_HIGHFREQ_MAX_HZ) {
            /* 16~20kHz 档：放宽周期跳变门限、缩短确认次数，降低“半频锁态”概率 */
            p_thr = ((uint32_t)s_last_period_us * 55u) / 100u;
            cand_need = 3u;
        } else {
            p_thr = ((uint32_t)s_last_period_us * 35u) / 100u; /* 周期瞬变>35% 视为可疑 */
            cand_need = 3u;
        }

        if (p_thr < 80u) {
            p_thr = 80u; /* 低频/高频都留一个最小门限，避免过敏 */
        }

        if (p_jump > p_thr && (d_jump > 120u || is_alias != 0u)) {
            /* 大幅跳变或疑似 1/2、2x 周期错捕获：先做多次确认再放行 */
            if (s_cand_cnt == 0u ||
                u32_abs_diff(per_us, s_cand_period_us) > 120u ||
                u32_abs_diff(duty_perm, s_cand_duty_perm) > 80u) {
                s_cand_period_us = (uint16_t)per_us;
                s_cand_duty_perm = (uint16_t)duty_perm;
                s_cand_cnt = 1u;
                return;
            }

            s_cand_cnt++;
            if (s_cand_cnt < cand_need) {
                return;
            }
            s_cand_cnt = 0u;
        } else {
            s_cand_cnt = 0u;
        }
    }

    TIM13_CC_Value1        = v1;
    TIM13_CC_Value2        = v2;
    TIM13_CC_InterruptFlag = 1u;

    HostPwm_PeriodUs   = (uint16_t)per_us;
    HostPwm_HighUs     = (uint16_t)high_us;
    HostPwm_PulseUs    = (uint16_t)high_us;
    HostPwm_DutyPermil = (uint16_t)duty_perm;
    s_last_period_us   = (uint16_t)per_us;
    s_last_duty_perm   = (uint16_t)duty_perm;
    HostPwm_Valid        = 1u;
    HostPwm_LastUpdateMs = Get_Systick_Cnt();
}

#if 1

static uint16_t s_cap_rise_ticks;
static uint16_t s_cap_period_ticks;
static uint16_t s_cap_high_ticks;
static uint8_t  s_cap_wait_fall;
static uint8_t  s_cap_have_rise;
static uint8_t  s_cap_period_fresh;
static uint8_t  s_cap_high_fresh;

static void Tim13_IC1_ArmRising(void)
{
    uint32_t ccer = TIM13->CCER;
    ccer &= ~(TIM_CCER_CC1P_Msk | TIM_CCER_CC1NP_Msk);
    ccer |= TIM_CCER_CC1E_Msk;
    TIM13->CCER = ccer;
}

static void Tim13_IC1_ArmFalling(void)
{
    uint32_t ccer = TIM13->CCER;
    ccer &= ~(TIM_CCER_CC1P_Msk | TIM_CCER_CC1NP_Msk);
    ccer |= TIM_CCER_CC1P_Msk | TIM_CCER_CC1E_Msk;
    TIM13->CCER = ccer;
}

static void Tim13_ConfigureChannel_AltEdge(void)
{
    TIM_ICInitTypeDef TIM_ICInitStruct;

    TIM_ICStructInit(&TIM_ICInitStruct);
    TIM_ICInitStruct.TIM_Channel     = TIM_Channel_1;
    TIM_ICInitStruct.TIM_ICPolarity  = TIM_ICPolarity_Rising;
    TIM_ICInitStruct.TIM_ICSelection = TIM_ICSelection_DirectTI;
    TIM_ICInitStruct.TIM_ICPrescaler = TIM_ICPSC_Div1;
    TIM_ICInitStruct.TIM_ICFilter    = 0x00;
    TIM_ICInit(TIM13, &TIM_ICInitStruct);
}

static void HostPwm_Tim13_SyncPolarityFromPin(void)
{
    s_cap_rise_ticks = 0u;
    s_cap_period_ticks = 0u;
    s_cap_high_ticks = 0u;
    s_cap_wait_fall = 0u;
    s_cap_have_rise = 0u;
    s_cap_period_fresh = 0u;
    s_cap_high_fresh = 0u;

    if (GPIO_ReadInputDataBit(INPWM_PORT, INPWM_PIN) != Bit_RESET) {
        Tim13_IC1_ArmFalling();
        s_cap_wait_fall = 1u;
        s_cap_have_rise = 1u;
        s_cap_rise_ticks = (uint16_t)TIM13->CNT;
    } else {
        Tim13_IC1_ArmRising();
    }
}

static void Tim13_Configure_SimpleBothEdge(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStruct;
    TIM_ICInitTypeDef       TIM_ICInitStruct;

    TIM_TimeBaseStructInit(&TIM_TimeBaseStruct);
    TIM_TimeBaseStruct.TIM_Prescaler         = (SYSCLK_HSI_60MHz / s_tim13_cnt_hz - 1u);
    TIM_TimeBaseStruct.TIM_CounterMode       = TIM_CounterMode_Up;
    TIM_TimeBaseStruct.TIM_Period            = 0xFFFFu;
    TIM_TimeBaseStruct.TIM_ClockDivision     = TIM_CKD_Div1;
    TIM_TimeBaseStruct.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM13, &TIM_TimeBaseStruct);

    TIM_InternalClockConfig(TIM13);
    TIM_SelectSlaveMode(TIM13, 0u); /* SMS=0 关闭从模式 */
    Tim13_ConfigureChannel_AltEdge();

    TIM_ClearFlag(TIM13, TIM_FLAG_CC1 | TIM_FLAG_CC1OF);
    TIM_ITConfig(TIM13, TIM_IT_CC1, ENABLE);

    HostPwm_Tim13_SyncPolarityFromPin();
}

static void Tim13_IRQHandler_SimpleBothEdge(void)
{
    if (TIM_GetITStatus(TIM13, TIM_IT_CC1) == RESET) {
        return;
    }

    {
        uint16_t cap = (uint16_t)TIM_GetCapture1(TIM13);

        if (TIM_GetFlagStatus(TIM13, TIM_FLAG_CC1OF) != RESET) {
            TIM_ClearITPendingBit(TIM13, TIM_IT_CC1);
            TIM_ClearFlag(TIM13, TIM_FLAG_CC1OF);
            HostPwm_Valid = 0u;
            HostPwm_Tim13_SyncPolarityFromPin();
            return;
        }

        TIM_ClearITPendingBit(TIM13, TIM_IT_CC1);

        if (s_need_capture_resync != 0u) {
            s_need_capture_resync = 0u;
            HostPwm_Tim13_SyncPolarityFromPin();
            return;
        }

        if (s_cap_wait_fall != 0u) {
            if (s_cap_have_rise != 0u) {
                s_cap_high_ticks = (uint16_t)(cap - s_cap_rise_ticks);
                s_cap_high_fresh = 1u;
            }
            Tim13_IC1_ArmRising();
            s_cap_wait_fall = 0u;
        } else {
            if (s_cap_have_rise != 0u) {
                s_cap_period_ticks = (uint16_t)(cap - s_cap_rise_ticks);
                s_cap_period_fresh = 1u;
            }
            s_cap_rise_ticks = cap;
            s_cap_have_rise = 1u;
            Tim13_IC1_ArmFalling();
            s_cap_wait_fall = 1u;

            if (s_cap_period_fresh != 0u && s_cap_high_fresh != 0u) {
                uint16_t period_ticks = s_cap_period_ticks;
                uint16_t high_ticks   = s_cap_high_ticks;
                s_cap_period_fresh = 0u;
                s_cap_high_fresh = 0u;

                if (period_ticks > 0u && high_ticks > 0u && high_ticks < period_ticks) {
                    HostPwm_ApplyPwmI((uint32_t)period_ticks + 1u, (uint32_t)high_ticks + 1u);
                }
            }
        }
    }
}

#endif /* runtime simple both-edge support */

#if (HOST_PWM_IC_CAP_MODE == 0)

static void Tim13_Configure_Pwmi(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStruct;
    TIM_ICInitTypeDef       TIM_ICInitStruct;

    TIM_TimeBaseStructInit(&TIM_TimeBaseStruct);
    TIM_TimeBaseStruct.TIM_Prescaler         = (SYSCLK_HSI_60MHz / s_tim13_cnt_hz - 1u);
    TIM_TimeBaseStruct.TIM_CounterMode       = TIM_CounterMode_Up;
    TIM_TimeBaseStruct.TIM_Period            = 0xFFFFu;
    TIM_TimeBaseStruct.TIM_ClockDivision     = TIM_CKD_Div1;
    TIM_TimeBaseStruct.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM13, &TIM_TimeBaseStruct);

    TIM_InternalClockConfig(TIM13);

    TIM_ICStructInit(&TIM_ICInitStruct);
    TIM_ICInitStruct.TIM_Channel     = TIM_Channel_1;
    TIM_ICInitStruct.TIM_ICPolarity  = HOST_PWM_IC_PWMI_CH1_POLARITY;
    TIM_ICInitStruct.TIM_ICSelection = TIM_ICSelection_DirectTI;
    TIM_ICInitStruct.TIM_ICPrescaler = TIM_ICPSC_Div1;
    TIM_ICInitStruct.TIM_ICFilter    = 0x00;
    TIM_PWMIConfig(TIM13, &TIM_ICInitStruct);

    TIM_SelectInputTrigger(TIM13, TIM_TS_TI1FP1);
    TIM_SelectSlaveMode(TIM13, TIM_SlaveMode_Reset);

    TIM_ClearFlag(TIM13, TIM_FLAG_CC1 | TIM_FLAG_CC2);
    TIM_ITConfig(TIM13, TIM_IT_CC1, ENABLE);
}

static void Tim13_IRQHandler_Pwmi(void)
{
    if (TIM_GetITStatus(TIM13, TIM_IT_CC1) == RESET) {
        return;
    }

    {
        uint32_t v1 = (uint32_t)TIM_GetCapture1(TIM13) + 1u;
        uint32_t v2 = (uint32_t)TIM_GetCapture2(TIM13) + 1u;
        FlagStatus oc1 = TIM_GetFlagStatus(TIM13, TIM_FLAG_CC1OF);
        FlagStatus oc2 = TIM_GetFlagStatus(TIM13, TIM_FLAG_CC2OF);

        TIM_ClearITPendingBit(TIM13, TIM_IT_CC1);

        if (oc1 != RESET) {
            TIM_ClearFlag(TIM13, TIM_FLAG_CC1OF);
        }
        if (oc2 != RESET) {
            TIM_ClearFlag(TIM13, TIM_FLAG_CC2OF);
        }
        if (oc1 != RESET || oc2 != RESET) {
            return;
        }

        HostPwm_ApplyPwmI(v1, v2);
    }
}

#endif /* HOST_PWM_IC_CAP_MODE == 0 */

void TIM13_Configure(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;

    TIM13_DbgIrqEnter = 0u;
    s_tim13_cnt_hz = HOST_PWM_IC_CNT_HZ_LOW;
    s_band_up_cnt = 0u;
    s_band_down_cnt = 0u;
    s_post_switch_blank = 0u;
    s_need_capture_resync = 0u;
    s_hi_duty_drop_cnt = 0u;

    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOA, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM13, ENABLE);

    GPIO_PinAFConfig(INPWM_PORT, INPWM_PIN_SOURCE, HOST_PWM_IC_PIN_AF);

    GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.GPIO_Pin   = INPWM_PIN;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_High;
#ifdef HOST_PWM_IC_GPIO_MODE
    GPIO_InitStruct.GPIO_Mode = (HOST_PWM_IC_GPIO_MODE);
#else
    GPIO_InitStruct.GPIO_Mode = Tim13HostPwm_PinMode();
#endif
    GPIO_Init(INPWM_PORT, &GPIO_InitStruct);

    TIM_DeInit(TIM13);

#if (HOST_PWM_IC_CAP_MODE == 0)
    Tim13_Configure_Pwmi();
    TIM_Cmd(TIM13, ENABLE);
#else
    Tim13_Configure_SimpleBothEdge();
    s_need_capture_resync = 1u;
    TIM_Cmd(TIM13, ENABLE);
#endif
}

void TIM13_PWM_InputCapture_IRQHandler(void)
{
#if (HOST_PWM_IC_CAP_MODE == 0)
    Tim13_IRQHandler_Pwmi();
#else
    Tim13_IRQHandler_SimpleBothEdge();
#endif
}

void TIM13_PWM_InputCapture_Sample(void)
{
    float Frequency, Duty;

    printf("\r\nTest %s", __FUNCTION__);
    printf("\r\nInjection frequency range : [20Hz, 100kHz] (PA15 / TIM13_CH1)\r\n");

    TIM13_Configure();

    while (1) {
        if (1u == TIM13_CC_InterruptFlag) {
            Frequency = (float)s_tim13_cnt_hz / (float)TIM13_CC_Value1;
            Duty = (float)TIM13_CC_Value2 / (float)TIM13_CC_Value1 * (float)100.0;

            if (Frequency >= 1000000.0f) {
                printf("\r\nFrequency = %0.1fMHz, Duty = %0.1f%%", Frequency / (float)1000000.0, Duty);
            } else if (Frequency >= 1000.0f) {
                printf("\r\nFrequency = %0.1fkHz, Duty = %0.1f%%", Frequency / (float)1000.0, Duty);
            } else {
                printf("\r\nFrequency = %0.1fHz,  Duty = %0.1f%%", Frequency, Duty);
            }

            TIM13_CC_InterruptFlag = 0u;
        }
    }
}
