#ifndef __PARAMETER_H
#define __PARAMETER_H


/*System setting*/
#define SYS_REFV                                    5.0//v
#define SYSCLK_HSI_60MHz                            60000000//Hz

#define PWMFREQ                                     20000//Hz
#define DEAD_TIME                                   1.0//us

#define HALL_TCY      															1	//us  
#define HALL_PSC_LOAD 	(u16)(SYSCLK_HSI_60MHz/1000000*HALL_TCY-1)		
#define HALL_PRIOD    															99999	//us   
/** TIM2 无 CC1(霍尔)时每次 Update 累加 1；周期约 HALL_PRIOD us。原 10≈1s 低速霍尔周期常>1s 会误清零 SpeedFdk */
#define HALL_LOST_UPDATE_MAX   45u

/* 速度环：低参考转速时 PI 易把 TIM1 比较值打到接近 0，平均转矩不足会失步；须小于 qOutMax(~1500) */
#define SPEED_LOOP_MIN_PWM_TICKS     90u
#define SPEED_LOOP_MIN_PWM_REF_MAX   2350u  /* 参考≤此值时启用抬升(约对应主机占空表的中低速段) */

#endif
