#include "st7789.h"
#include "stm32f4xx.h"
#include <string.h>

#define LCD_CS_PIN   (1U<<0) // PB0
#define LCD_DC_PIN   (1U<<1) // PB1
#define LCD_RST_PIN  (1U<<2) // PB2

static inline void cs_low(void)  { GPIOB->BSRR = (LCD_CS_PIN<<16); }
static inline void cs_high(void) { GPIOB->BSRR = LCD_CS_PIN; }
static inline void dc_cmd(void)  { GPIOB->BSRR = (LCD_DC_PIN<<16); }
static inline void dc_data(void) { GPIOB->BSRR = LCD_DC_PIN; }
static inline void rst_low(void) { GPIOB->BSRR = (LCD_RST_PIN<<16); }
static inline void rst_high(void){ GPIOB->BSRR = LCD_RST_PIN; }

static void spi_init(void) {
    // enable clocks
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;

    // PA5 PA7 alternate AF5
    GPIOA->MODER &= ~((3U<<(5*2))|(3U<<(7*2)));
    GPIOA->MODER |=  ((2U<<(5*2))|(2U<<(7*2)));
    GPIOA->AFR[0] |= (5U<<(5*4)) | (5U<<(7*4));

    // PB0 PB1 PB2 outputs
    GPIOB->MODER &= ~((3U<<(0*2))|(3U<<(1*2))|(3U<<(2*2)));
    GPIOB->MODER |=  ((1U<<(0*2))|(1U<<(1*2))|(1U<<(2*2)));

    // SPI1 master, CPOL=0 CPHA=0, BR prescaler (div16)
    SPI1->CR1 = SPI_CR1_MSTR | SPI_CR1_SSM | SPI_CR1_SSI;
    SPI1->CR1 |= (3U<<3); // BR  /8 or /16 depending on clock; tune if needed
    SPI1->CR1 |= SPI_CR1_SPE;
}

static void spi_write(uint8_t b) {
    while (!(SPI1->SR & SPI_SR_TXE));
    SPI1->DR = b;
    while (SPI1->SR & SPI_SR_BSY);
}

static void send_cmd(uint8_t cmd) {
    dc_cmd(); cs_low();
    spi_write(cmd);
    cs_high();
}
static void send_data(uint8_t *data, uint32_t len) {
    dc_data(); cs_low();
    for (uint32_t i=0;i<len;i++) spi_write(data[i]);
    cs_high();
}

static void st7789_hw_reset(void) {
    rst_low(); for (volatile int i=0;i<200000;i++);
    rst_high(); for (volatile int i=0;i<200000;i++);
}

void ST7789_Init(void) {
    spi_init();
    st7789_hw_reset();

    // minimal init sequence (not exhaustive). For robust init add full ST7789 sequence.
    send_cmd(0x01); // SWRESET
    for (volatile int i=0;i<300000;i++);
    send_cmd(0x11); // SLPOUT
    for (volatile int i=0;i<300000;i++);
    send_cmd(0x3A); // COLMOD
    uint8_t colmod = 0x55; // 16bit/pixel
    send_data(&colmod,1);
    send_cmd(0x36); // MADCTL (rotation)
    uint8_t mad = 0x00;
    send_data(&mad,1);
    send_cmd(0x29); // DISPON
    for (volatile int i=0;i<300000;i++);
}

// helper: set address window (x0,y0)-(x1,y1)
static void set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    uint8_t buf[4];
    send_cmd(0x2A); // CASET
    buf[0] = (x0 >> 8) & 0xFF; buf[1] = x0 & 0xFF; buf[2] = (x1>>8)&0xFF; buf[3] = x1 & 0xFF;
    send_data(buf,4);
    send_cmd(0x2B); // RASET
    buf[0] = (y0 >> 8) & 0xFF; buf[1] = y0 & 0xFF; buf[2] = (y1>>8)&0xFF; buf[3] = y1 & 0xFF;
    send_data(buf,4);
    send_cmd(0x2C); // RAMWR
}

void ST7789_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    if (x >= ST7789_WIDTH || y >= ST7789_HEIGHT) return;
    if (x + w - 1 >= ST7789_WIDTH)  w = ST7789_WIDTH - x;
    if (y + h - 1 >= ST7789_HEIGHT) h = ST7789_HEIGHT - y;
    set_window(x,y,x+w-1,y+h-1);
    uint32_t pixels = (uint32_t)w * h;
    uint8_t data[2];
    data[0] = (color >> 8) & 0xFF;
    data[1] = color & 0xFF;
    dc_data(); cs_low();
    for (uint32_t i=0;i<pixels;i++) {
        spi_write(data[0]); spi_write(data[1]);
    }
    cs_high();
}

void ST7789_FillScreen(uint16_t color) {
    ST7789_FillRect(0,0,ST7789_WIDTH,ST7789_HEIGHT,color);
}

/* Tiny 5x7 font for numbers/letters (very small). For brevity we implement only ASCII digits+basic letters in WriteString
   In a longer implementation you would include a full font table. Here we'll fake a simple text by drawing 8x8 boxes per char.
*/

static uint16_t cursor_x = 0, cursor_y = 0;
void ST7789_SetCursor(uint16_t x, uint16_t y) {
    cursor_x = x; cursor_y = y;
}

void ST7789_WriteString(const char* s, const void* font, uint16_t color) {
    // naive: draw each character as a filled rectangle to keep it simple
    while (*s) {
        if (*s == '\n') { cursor_y += 12; cursor_x = 0; s++; continue; }
        uint16_t cw = 8, ch = 10;
        // draw char box background black then char as color pixels (placeholder)
        ST7789_FillRect(cursor_x, cursor_y, cw, ch, color);
        cursor_x += (cw + 2);
        if (cursor_x + cw >= ST7789_WIDTH) { cursor_x = 0; cursor_y += ch + 2; }
        s++;
    }
}

/* placeholder fonts */
const void* Font_7x10 = 0;
const void* Font_11x18 = 0;
