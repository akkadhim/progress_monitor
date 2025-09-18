#pragma once
#include <stdint.h>
#include <MD_MAX72xx.h>

#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define CS_PIN   14
#define CLK_PIN  27
#define DIN_PIN  26
#define NUM_DEVICES 2

extern MD_MAX72XX mx;

// Basic display functions
void initDisplay();
void setPixel16x8(int col, int row, bool on);
void clearMatrix16x8();
void drawChar16x8(int xOffset, char c);

// Bar display functions
void drawBar16x8(uint8_t col, uint8_t level);
void showGpuUsage(uint8_t col, int percent);

// Matrix-wide display functions (from displayTask.h)
void showIpOnMatrix();
void showTextOnMatrix(String text);