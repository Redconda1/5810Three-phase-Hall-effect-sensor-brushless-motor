/**
 * @file     board.c
 * @author   Motor TEAM
 * @brief    This file provides all the functions for the board level support package.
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
#define _BOARD_C_

/** Files includes */
#include "board.h"
#include "drv_inc.h"
#include "parameter.h"
#include "hallhandle.h"
#include "tim13_pwm_inputcapture.h"

/* 每机械转 5 个完整方波周期（50% 占空比 → 每周期 2 次翻转） */
#ifndef FG_PULSES_PER_MECH_REV
#define FG_PULSES_PER_MECH_REV  5u
#endif
#define FG_TOGGLES_NUM          (FG_PULSES_PER_MECH_REV * 2u)
#define FG_HALL_EDGES_DEN       (6u * POLEPAIRS)

/* FG accumulator for Bresenham-style toggle */
static uint16_t g_FgAcc;

volatile uint16_t HostPwm_PulseUs = 1500;
volatile uint16_t HostPwm_PeriodUs = 0;
volatile uint16_t HostPwm_HighUs = 0;
volatile uint16_t HostPwm_DutyPermil = 0;
volatile uint32_t HostPwm_LastUpdateMs = 0;
volatile uint8_t  HostPwm_Valid = 0;

/**
 * @addtogroup MM32_Hardware_Driver_Layer
 * @{
 */

/**
 * @addtogroup Bsp
 * @{
 */

/**
 * @brief    : This function describes the underlying configuration of the comparator.
 * @param      pGpio : GPIO port
 *             u16Pin : GPIO pin number
 *             sMode : GPIO mode
 * @retval   : None
 */
void Gpio_Mode_Set(GPIO_TypeDef* pGpio, uint16_t u16Pin, GPIOMode_TypeDef sMode)
{
	uint32_t tmpreg = sMode & 0x0F;
    
    if (sMode & 0x10)
    {
        tmpreg |= 0x01;
    }
    
    if (u16Pin < 8)
    {
        pGpio->CRL = (pGpio->CRL & ~(((uint32_t)0x0F) << ((u16Pin - 0) * 4))) 
                    | tmpreg << ((u16Pin - 0) * 4);
    }
    else
    {
        pGpio->CRH = (pGpio->CRH & ~(((uint32_t)0x0F) << ((u16Pin - 8) * 4))) 
                    | tmpreg << ((u16Pin - 8) * 4);
    }

    if(GPIO_Mode_IPD == sMode)
    {
        pGpio->BSRR = (1UL << u16Pin);
    }
    else
    {
        pGpio->BRR = (1UL << u16Pin);
    }
}

void Bsp_Op_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_StructInit(&GPIO_InitStructure);

    RCC_AHBPeriphClockCmd(OPAMP_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin     = OPAMP2_OUT_PIN;
    GPIO_InitStructure.GPIO_Mode    = GPIO_Mode_AIN;
    GPIO_Init(OPAMP2_OUT_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin     = OPAMP2_INM_PIN;
    GPIO_InitStructure.GPIO_Mode    = GPIO_Mode_AIN;
    GPIO_Init(OPAMP2_INM_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin     = OPAMP2_INP_PIN;
    GPIO_InitStructure.GPIO_Mode    = GPIO_Mode_AIN;
    GPIO_Init(OPAMP2_INP_PORT, &GPIO_InitStructure);
}

void Bsp_Adc_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_StructInit(&GPIO_InitStructure);

    RCC_AHBPeriphClockCmd(ADC_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Mode    = GPIO_Mode_AIN;

    GPIO_InitStructure.GPIO_Pin     = VR_PIN;
    GPIO_Init(VR_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin     = VBUS_PIN;
    GPIO_Init(VBUS_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin     = ISUM_PIN;
    GPIO_Init(ISUM_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin     = NTC_PIN;
    GPIO_Init(NTC_PORT, &GPIO_InitStructure);
}

void Bsp_Comp_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_StructInit(&GPIO_InitStructure);

    RCC_AHBPeriphClockCmd(COMP_GPIO_CLK, ENABLE);
	
    GPIO_InitStructure.GPIO_Pin = COMP_INP_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_High;
    GPIO_Init(COMP_INP_PORT, &GPIO_InitStructure);
}

void Bsp_Hall_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

    RCC_AHBPeriphClockCmd(HALL_GPIO_CLK, ENABLE);       //GPIOA|GPIOB

    GPIO_InitStructure.GPIO_Pin = HALLU_PIN | HALLV_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_High;
    GPIO_Init(HALLU_PORT, &GPIO_InitStructure);
	
	  GPIO_InitStructure.GPIO_Pin = HALLW_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_High;
    GPIO_Init(HALLW_PORT, &GPIO_InitStructure);
	
    GPIO_PinAFConfig(HALLU_PORT, HALLU_PIN_SOURCE, HALLU_PIN_AF); /* PA11 H1, TIM2 hall */
    GPIO_PinAFConfig(HALLV_PORT, HALLV_PIN_SOURCE, HALLV_PIN_AF); /* PA8  H2 */
    GPIO_PinAFConfig(HALLW_PORT, HALLW_PIN_SOURCE, HALLW_PIN_AF); /* PB2  H3 */
}

//void Bsp_Led_Init(void)
//{
//    GPIO_InitTypeDef GPIO_InitStructure;
//    GPIO_StructInit(&GPIO_InitStructure);
//    RCC_AHBPeriphClockCmd(LED_RCC_CLOCKGPIO, ENABLE);

//    GPIO_InitStructure.GPIO_Pin     =  LED1_PIN;
//    GPIO_InitStructure.GPIO_Speed   = GPIO_Speed_High;
//    GPIO_InitStructure.GPIO_Mode    = GPIO_Mode_Out_PP;
//    GPIO_Init(LED1_PORT, &GPIO_InitStructure);

//}

void Bsp_Pwm_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_StructInit(&GPIO_InitStructure);
	
		/* PWM Clock Enable */
    RCC_AHBPeriphClockCmd(BLDC1_GPIO_CLK, ENABLE);
	
		/*selects the pin to used as Alternate function of PWM*/
    GPIO_PinAFConfig(BLDC1_UH_PORT, BLDC1_UH_PIN_SRC, BLDC1_UH_PIN_AF);
    GPIO_PinAFConfig(BLDC1_VH_PORT, BLDC1_VH_PIN_SRC, BLDC1_VH_PIN_AF);
    GPIO_PinAFConfig(BLDC1_WH_PORT, BLDC1_WH_PIN_SRC, BLDC1_WH_PIN_AF);

    GPIO_PinAFConfig(BLDC1_UL_PORT, BLDC1_UL_PIN_SRC, BLDC1_UL_PIN_AF);
    GPIO_PinAFConfig(BLDC1_VL_PORT, BLDC1_VL_PIN_SRC, BLDC1_VL_PIN_AF);
    GPIO_PinAFConfig(BLDC1_WL_PORT, BLDC1_WL_PIN_SRC, BLDC1_WL_PIN_AF);	

		/*Configure GPIO pin : PWM_Pin */
    GPIO_InitStructure.GPIO_Pin     = BLDC1_UH_PIN;
    GPIO_InitStructure.GPIO_Speed   = GPIO_Speed_High;
    GPIO_InitStructure.GPIO_Mode    = GPIO_Mode_AF_PP;
    GPIO_Init(BLDC1_UH_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = BLDC1_VH_PIN;
    GPIO_Init(BLDC1_VH_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = BLDC1_WH_PIN;
    GPIO_Init(BLDC1_WH_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = BLDC1_UL_PIN;
    GPIO_Init(BLDC1_UL_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = BLDC1_VL_PIN;
    GPIO_Init(BLDC1_VL_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = BLDC1_WL_PIN;
    GPIO_Init(BLDC1_WL_PORT, &GPIO_InitStructure);
}


void Bsp_Gpio_Init(void)
{
//    Bsp_Led_Init();
    Bsp_Op_Init();
    Bsp_Adc_Init();
    Bsp_Pwm_Init();
    Bsp_Hall_Init();
}

void Board_ADC_Init(void)
{
   /*ADC  RANK Array*/
    ADC_Channel_TypeDef sUserAdc1Channel[4];

    /* Configure the ADC RANK Sequence*/

    /* Keep anychannel indices monotonic: 0,1,2 */
    sUserAdc1Channel[0].u8Rank = VBUS_RANK;
    sUserAdc1Channel[0].sAdcChannel = VBUS_CHANNEL;
    sUserAdc1Channel[0].pNext = &sUserAdc1Channel[1];
    sUserAdc1Channel[1].u8Rank = ISUM_RANK;
    sUserAdc1Channel[1].sAdcChannel = ISUM_CHANNEL;
    sUserAdc1Channel[1].pNext = &sUserAdc1Channel[2];
    sUserAdc1Channel[2].u8Rank = VR_RANK;
    sUserAdc1Channel[2].sAdcChannel = VR_CHANNEL;
    sUserAdc1Channel[2].pNext = &sUserAdc1Channel[3];
    sUserAdc1Channel[3].u8Rank = NTC_RANK;
    sUserAdc1Channel[3].sAdcChannel = NTC_CHANNEL;
    sUserAdc1Channel[3].pNext = NULL;
    /* Select the ADC external trigger source of the ADC is T1_CC4*/
    Drv_Adc_Basic_Init(ADC1, ADC_ExtTrig_T1_CC4);

     /* Select the ADC sample time*/
    Drv_Adc_Channel_Init(ADC1, sUserAdc1Channel, ADC_SampleTime_2_5); 

}

void Board_Comp_Init(void)
{
    COMP_Input_TypeDef sUserCompInput;
    sUserCompInput.sCompInvertingInput = COMP_INVERTING;
    sUserCompInput.sCompNonInvertingInput = COMP_NON_INVERTING;
    sUserCompInput.u8CompCrvSelect = COMP_CRV_VOLTAGE_SELECT;
    Drv_Comp_Init(COMP_NUMBER, &sUserCompInput);
}

void Drv_Hall_Init(u32 arr, u16 psc)
{
    TIM_TimeBaseInitTypeDef  TIM_TimeBaseStruct;
		TIM_ICInitTypeDef  TIM_ICInitStruct;

		RCC_APB1PeriphClockCmd(RCC_APB1ENR_TIM2_Msk, ENABLE); 

		TIM_TimeBaseStructInit(&TIM_TimeBaseStruct);
    TIM_TimeBaseStruct.TIM_Period = arr;
    TIM_TimeBaseStruct.TIM_Prescaler = psc;
    //Setting Clock Segmentation
    TIM_TimeBaseStruct.TIM_ClockDivision = TIM_CKD_Div1;
    TIM_TimeBaseStruct.TIM_RepetitionCounter = 0;
    ///TIM Upward Counting Mode
    TIM_TimeBaseStruct.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStruct);

    TIM_ICStructInit(&TIM_ICInitStruct);
    TIM_ICInitStruct.TIM_Channel = TIM_Channel_1;
    TIM_ICInitStruct.TIM_ICPolarity = TIM_ICPolarity_BothEdge;
    TIM_ICInitStruct.TIM_ICSelection = TIM_ICSelection_DirectTI;
    TIM_ICInitStruct.TIM_ICPrescaler = TIM_ICPSC_Div1;
    TIM_ICInitStruct.TIM_ICFilter = 0x08;
    TIM_ICInit(TIM2, &TIM_ICInitStruct);    //Configure PWM
    TIM_SelectHallSensor(TIM2,ENABLE);
    
    TIM_UpdateRequestConfig(TIM2,TIM_UpdateSource_Regular);

    TIM_SelectInputTrigger(TIM2, TIM_TS_TI1F_ED); 
    TIM_SelectSlaveMode(TIM2, TIM_SlaveMode_Reset); //Configuration in master-slave reset mode
    TIM_SelectMasterSlaveMode(TIM2, TIM_MasterSlaveMode_Enable);

    TIM_Cmd(TIM2, ENABLE);

    /* PB1 = TIM2_CH4(AF0)。FG 用 PB1 做通用开漏 GPIO 时须关 CC4E，否则外设输出与 ODR 翻转冲突 */
    TIM_CCxCmd(TIM2, TIM_Channel_4, TIM_CCx_Disable);
}

/**
 * @brief PA15 TIM13 PWMI 主机 PWM（DRIVE/tim13_pwm_inputcapture）；PB1: FG 开漏输出（非 USART）。
 */
void Bsp_HostPwm_Uart_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_AHBPeriphClockCmd(RCC_AHBENR_GPIOA_Msk | RCC_AHBENR_GPIOB_Msk, ENABLE);

#if (PB1_FUNCTION_MODE == 1)
    /* PB1：FG 输出（模式 0 时 PB1 给 USART TX，此处不初始化 FG） */
    GPIO_PinAFConfig(FG_OUT_PORT, FG_OUT_PIN_SOURCE, FG_OUT_GPIO_AF);
    GPIO_StructInit(&GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin   = FG_OUT_PIN;
#if (FG_USE_PUSH_PULL_OUTPUT != 0)
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
#else
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_OD;
#endif
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_High;
    GPIO_Init(FG_OUT_PORT, &GPIO_InitStructure);
#if (FG_USE_PUSH_PULL_OUTPUT == 0)
    FG_OUT_PORT->DCR = (FG_OUT_PORT->DCR & ~GPIO_DCR_PX1) | GPIO_DCR_PX1_MODE2;
#endif
    GPIO_SetBits(FG_OUT_PORT, FG_OUT_PIN);
    g_FgAcc = 0;
#endif

    TIM13_Configure();
}

void Bsp_DebugUart_Init(void)
{
#if (PB1_FUNCTION_MODE == 0)
    GPIO_InitTypeDef gpio;
    USART_InitTypeDef uart;

    RCC_AHBPeriphClockCmd(RCC_AHBENR_GPIOB_Msk, ENABLE);
    RCC_APB1PeriphClockCmd(DBG_UART_CLK, ENABLE);

    GPIO_PinAFConfig(DBG_UART_TX_PORT, DBG_UART_TX_PIN_SOURCE, DBG_UART_TX_AF);
    GPIO_StructInit(&gpio);
    gpio.GPIO_Pin   = DBG_UART_TX_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_High;
    GPIO_Init(DBG_UART_TX_PORT, &gpio);

    USART_StructInit(&uart);
    uart.USART_BaudRate = 115200;
    uart.USART_Mode     = USART_Mode_Tx;
    USART_Init(DBG_UART, &uart);
    USART_TxCmd(DBG_UART, ENABLE);
    USART_Cmd(DBG_UART, ENABLE);
#endif
}

void Bsp_Fg_OnValidHallEdge(void)
{
#if (PB1_FUNCTION_MODE == 1)
    uint32_t acc = (uint32_t)g_FgAcc + (uint32_t)FG_TOGGLES_NUM;
    while (acc >= (uint32_t)FG_HALL_EDGES_DEN) {
        FG_OUT_PORT->ODR ^= FG_OUT_PIN;
        acc -= (uint32_t)FG_HALL_EDGES_DEN;
    }
    g_FgAcc = (uint16_t)acc;
#endif
}

void Bsp_Fg_Stop(void)
{
#if (PB1_FUNCTION_MODE == 1)
    g_FgAcc = 0;
    GPIO_SetBits(FG_OUT_PORT, FG_OUT_PIN);
#endif
}

void Peripheral_Init(void)
{
    Board_ADC_Init();
    Drv_Opamp_Init();
    Drv_Pwm_Init(TIM1, SYSCLK_HSI_60MHz / 2 / PWMFREQ, SYSCLK_HSI_60MHz / 1000000 * DEAD_TIME);
    Drv_Iwdg_Init();
    Drv_Hall_Init(HALL_PRIOD, HALL_PSC_LOAD);
    Bsp_HostPwm_Uart_Init();
    Bsp_DebugUart_Init();
    Drv_Hwdiv_Init();
}


/**
  * @}
*/

/**
  * @}
*/
