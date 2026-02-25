#ifndef __MQ135_H
#define __MQ135_H

#include "stm32f10x.h"

typedef struct {
    u16   adc;       /* raw ADC value (0~4095) */
    float vout;      /* sensor output voltage (V) */
    float rs_kohm;   /* sensor resistance Rs (kΩ) */
    float ratio;     /* Rs/R0 ratio */
    float ppm;       /* estimated eCO2 concentration (ppm) */
} MQ135_Data;

void  MQ135_Init(float r0_kohm);
void  MQ135_SetR0(float r0_kohm);
float MQ135_GetR0(void);
void  MQ135_ComputeFromADC(u16 adc_value, MQ135_Data *out);
float MQ135_CalibrateR0(u16 (*adc_read_func)(void), u16 count, u16 interval_ms, float clean_air_ppm);

#endif
