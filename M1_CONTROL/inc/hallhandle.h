#ifndef __HALLHANDLE_H
#define __HALLHANDLE_H
#include <string.h>
#include <stdint.h>

#define	POLEPAIRS		5
#define SPEEDX			60000000/POLEPAIRS

#define 	CW					1  
#define 	CCW					-1 

/*
 * ========== 试机：只改下面两行，保存、编译、烧录 ==========
 *
 * 【行 A】霍尔解码方向：找到下面 #define MOTORDIR CW，把 CW 改成 CCW 试，再改回。
 *
 * 【行 B】换向对齐（先试 CW 下 0→1→2→3→4→5；再换 CCW 后同样扫一遍）：
 *   #define HALL_COMM_OFFSET  0u
 *   #define HALL_COMM_OFFSET  1u
 *   … 直到 5u
 *
 * 每次只改一个变量，Rebuild All。
 */
#ifndef MOTORDIR
#define MOTORDIR CW
#endif

/**
 * 霍尔码与电机相线/焊盘不一致时，在不改 MotorDrive 表的前提下，把换向沿电角度
 * 旋转若干步（步序为实测顺序 5→4→6→2→3→1 的一环）。
 */
#ifndef HALL_COMM_OFFSET
#define HALL_COMM_OFFSET  1u
#endif
uint8_t HallCommuteRemap(uint8_t raw);

#define HALLTYPE_DEFAULTS	{					0, \
                                    0, \
                                    CW, \
																		0, \
                                    0, \
                                    {0,0,0,0,0,0}, \
                                    0, \
																	}

typedef struct
{
  uint8_t RunHallValue;   	
  uint8_t PreHallValue;   
	int8_t	CMDDIR;
	int16_t SpeedTemp;
	uint8_t Time100msCNT;
	uint32_t HallTime[6];		
	uint32_t HallTimeSum;
}
HALLType;


extern uint8_t ReadHallValue;
extern uint8_t PreHallValue;
extern HALLType HALL1;					

extern uint8_t HALL_JudgeState(void);
extern uint8_t HALL_ReadHallPorts(void);
extern void HALLCheck(uint8_t HallValue);

#endif

