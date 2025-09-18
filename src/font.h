#pragma once
#include <stdint.h>

// 5x7 font for ASCII characters (space, digits, A-Z, a-z, dot)
extern const uint8_t font5x7[][5];
extern int getFontIndex(char c);
