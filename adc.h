#ifndef __ADC_H
#define __ADC_H

#include "stm32f10x.h"

void ADC1_Init(void);
u16  ADC1_Read_Channel(u8 ch);

#endif
