#ifndef __PI_CONTROLLER_H
#define __PI_CONTROLLER_H

#include <string.h>
#include <stdint.h>

typedef struct {
	   signed   long  qdSum;
	   signed   int   qKp;
	   signed   int   qKi;
	   signed   int   qOutMax;
	   signed   int   qOutMin;
	   signed   int   qInRef;
	   signed   int   qInMeas;
	   signed   int   qOut;
}tPIParm;

extern tPIParm Speed;

extern void InitPI(void); 
extern void CalcPI(tPIParm *pParm); 

#endif
