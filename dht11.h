#ifndef __DHT11_H
#define __DHT11_H

#include "stm32f10x.h"

/*
 * DHT11 data pin: PA11
 *
 * Bit-band addresses for GPIOA ODR (output) and IDR (input).
 * Formula: alias = 0x42000000 + (reg - 0x40000000) * 32 + bit * 4
 */
#define GPIOA_ODR_Addr   (GPIOA_BASE + 0x0C)   /* 0x4001080C */
#define GPIOA_IDR_Addr   (GPIOA_BASE + 0x08)   /* 0x40010808 */

#define PAout(n)  (*((volatile uint32_t *)(0x42000000 + ((GPIOA_ODR_Addr - 0x40000000) << 5) + ((n) << 2))))
#define PAin(n)   (*((volatile uint32_t *)(0x42000000 + ((GPIOA_IDR_Addr - 0x40000000) << 5) + ((n) << 2))))

#define DHT11_DQ_OUT  PAout(11)   /* write PA11 */
#define DHT11_DQ_IN   PAin(11)    /* read  PA11 */

/* Switch PA11 to push-pull output */
#define DHT11_IO_OUT() \
    do { \
        GPIO_InitTypeDef _g; \
        _g.GPIO_Pin   = GPIO_Pin_11; \
        _g.GPIO_Mode  = GPIO_Mode_Out_PP; \
        _g.GPIO_Speed = GPIO_Speed_50MHz; \
        GPIO_Init(GPIOA, &_g); \
    } while(0)

/* Switch PA11 to pull-up input */
#define DHT11_IO_IN() \
    do { \
        GPIO_InitTypeDef _g; \
        _g.GPIO_Pin   = GPIO_Pin_11; \
        _g.GPIO_Mode  = GPIO_Mode_IPU; \
        _g.GPIO_Speed = GPIO_Speed_50MHz; \
        GPIO_Init(GPIOA, &_g); \
    } while(0)

u8 DHT11_Init(void);
u8 DHT11_Read_Data(u8 *temp, u8 *humi);

#endif
