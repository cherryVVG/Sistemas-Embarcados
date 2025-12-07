#ifndef ST7789_H
#define ST7789_H
#include <stdint.h>

#define ST7789_WIDTH  240
#define ST7789_HEIGHT 240

// Colors RGB565
#define ST7789_BLACK 0x0000
#define ST7789_WHITE 0xFFFF
#define ST7789_RED   0xF800
#define ST7789_GREEN 0x07E0
#define ST7789_BLUE  0x001F
#define ST7789_CYAN  0x07FF

void ST7789_Init(void);
void ST7789_FillScreen(uint16_t color);
void ST7789_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ST7789_SetCursor(uint16_t x, uint16_t y);
void ST7789_WriteString(const char* s, const void* font, uint16_t color);

// A couple of small font handles (placeholders)
extern const void* Font_7x10;
extern const void* Font_11x18;

#endif
