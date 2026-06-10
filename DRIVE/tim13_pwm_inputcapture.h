/***********************************************************************************************************************
    @file    tim13_pwm_inputcapture.h
    @brief   TIM13 PA15：CAP_MODE=0 为 PWMI+从模式复位；=1 为 CH1 双沿软件解码。AF 见 HOST_PWM_IC_PIN_AF。
              NVIC 由 Interrupt_Init 配置。
  *********************************************************************************************************************/
#ifndef _TIM13_PWM_INPUTCAPTURE_H_
#define _TIM13_PWM_INPUTCAPTURE_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_conf.h"

extern volatile uint32_t TIM13_CC_InterruptFlag;
extern volatile uint32_t TIM13_CC_Value1;
extern volatile uint32_t TIM13_CC_Value2;
/** TIM13_IRQHandler 入口计数（含 CC1 以外源）；为 0 表示 NVIC/引脚/TI1 未进中断 */
extern volatile uint32_t TIM13_DbgIrqEnter;

void TIM13_Configure(void);
void TIM13_PWM_InputCapture_IRQHandler(void);
void TIM13_PWM_InputCapture_Sample(void);

#ifdef __cplusplus
}
#endif

#endif /* _TIM13_PWM_INPUTCAPTURE_H_ */
