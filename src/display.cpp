#include "display.h"
#include "font.h"

void setPixel16x8(int col, int row, bool on)
{
    if (col < 0 || col > 15 || row < 0 || row > 7)
        return;

    uint8_t actualCol;
    uint8_t rowOffset;

    if (col <= 7)
    {
        actualCol = col;
        rowOffset = 0;
    }
    else
    {
        actualCol = col - 8;
        rowOffset = 8;
    }

    mx.setPoint(actualCol, rowOffset + row, on);
}

void clearMatrix16x8()
{
    for (int c = 0; c < 16; c++)
    {
        for (int r = 0; r < 8; r++)
        {
            setPixel16x8(c, r, false);
        }
    }
}

void drawChar16x8(int xOffset, char c)
{
    int index = getFontIndex(c);
    int yOffset = 1;
    for (int x = 0; x < 5; x++)
    {
        uint8_t column = font5x7[index][x];
        for (int y = 0; y < 7; y++)
        {
            bool pixelOn = column & (1 << y);
            setPixel16x8(xOffset + x, y + yOffset, pixelOn);
        }
    }
}
#include "display.h"

MD_MAX72XX mx(HARDWARE_TYPE, DIN_PIN, CLK_PIN, CS_PIN, NUM_DEVICES);

void initDisplay()
{
    mx.begin();
    mx.control(MD_MAX72XX::INTENSITY, 8);
    mx.clear();
}

void drawBar16x8(uint8_t col, uint8_t level)
{
    if (col < 1 || col > 16)
        return;
    if (level > 8)
        level = 8;

    uint8_t actualCol;
    uint8_t rowOffset;

    if (col <= 8)
    {
        actualCol = col - 1;
        rowOffset = 0;
    }
    else
    {
        actualCol = col - 9;
        rowOffset = 8;
    }

    for (int r = 0; r < 8; r++)
    {
        mx.setPoint(actualCol, rowOffset + r, false);
    }

    for (int r = 0; r < level; r++)
    {
        mx.setPoint(actualCol, rowOffset + (7 - r), true);
    }
}

void showGpuUsage(uint8_t col, int percent)
{
    int level = map(percent, 0, 100, 0, 8);
    drawBar16x8(col, level);
}
