#ifndef __OELD_DATA_H
#define __OELD_DATA_H

#include <stdint.h>

/* Number of bytes in one UTF-8 encoded Chinese character */
#define OLED_CHN_CHAR_WIDTH   3

typedef struct {
    char    Index[OLED_CHN_CHAR_WIDTH + 1]; /* UTF-8 character string (3 bytes + '\0') */
    uint8_t Data[32];                        /* 16x16 bitmap, 32 bytes */
} ChineseCell_t;

extern const uint8_t      OLED_F8x16[][16];
extern const uint8_t      OLED_F6x8[][6];
extern const ChineseCell_t OLED_CF16x16[];
extern const uint8_t      Diode[];

#endif
