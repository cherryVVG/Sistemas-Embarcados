#include <stdio.h>
#include <string.h>
#include <math.h>

#include "delay.h"
#include "st7789.h"
#include "hc_sr04.h"
#include "hc12.h"
#include "mpu6050.h"
#include "events.h"
#include "serial.h"
#include "stm32f4xx.h"

static uint32_t shake_count = 0;
static uint32_t tilt_count = 0;
static uint32_t impact_count = 0;

int main(void)
{
    delay_init();
    serial_stdio_init(115200);

    // DISPLAY
    st7789_init();
    st7789_fill_screen(C_BLACK);

    // RF
    HC12_Init(9600);

    // SENSORES
    i2c1_init_100k(42000000);
    mpu6050_init();
    HC_SR04_Init();

    // LEDs
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    GPIOA->MODER |= (1<<(0*2)) | (1<<(1*2)) | (1<<(8*2));

    char text[64];

    uint32_t last_sample = 0;

    // Títulos fixos
    st7789_draw_text_5x7(10, 10, "Shake:",  C_GREEN, 2, 0, 0);
    st7789_draw_text_5x7(10, 40, "Tilt:",   C_YELL,  2, 0, 0);
    st7789_draw_text_5x7(10, 70, "Impact:", C_RED,   2, 0, 0);

    // edge detection
    uint8_t prev_shake = 0, prev_tilt = 0, prev_impact = 0;
    uint32_t last_shake_ts = 0, last_tilt_ts = 0, last_impact_ts = 0;

    const uint32_t COOLDOWN_SHAKE_MS  = 200;
    const uint32_t COOLDOWN_TILT_MS   = 300;
    const uint32_t COOLDOWN_IMPACT_MS = 500;

    for(;;)
    {
        uint32_t now = millis();
        if ((now - last_sample) < 30)
            continue;
        last_sample = now;

        // Ler sensores
        mpu6050_raw_t imu;
        mpu6050_read_all(&imu);
        float dist = HC_SR04_GetDistance_cm();

        event_t ev;
        detect_events(&imu, dist, &ev);

        // ===== SHAKE =====
        if (ev.shake && !prev_shake)
        {
            if ((now - last_shake_ts) >= COOLDOWN_SHAKE_MS)
            {
                shake_count++;
                last_shake_ts = now;

                GPIOA->BSRR = (1<<0);

                st7789_fill_rect(120, 10, 100, 20, C_BLACK);
                sprintf(text, "%lu", (unsigned long)shake_count);
                st7789_draw_text_5x7(120, 10, text, C_WHITE, 2, 0, 0);

                HC12_SendString("SHAKE\r\n");
            }
        }
        if (!ev.shake) GPIOA->BSRR = (1<<(0+16));
        prev_shake = ev.shake;

        // ===== TILT =====
        if (ev.tilt && !prev_tilt)
        {
            if ((now - last_tilt_ts) >= COOLDOWN_TILT_MS)
            {
                tilt_count++;
                last_tilt_ts = now;

                GPIOA->BSRR = (1<<1);

                st7789_fill_rect(120, 40, 100, 20, C_BLACK);
                sprintf(text, "%lu", (unsigned long)tilt_count);
                st7789_draw_text_5x7(120, 40, text, C_WHITE, 2, 0, 0);

                HC12_SendString("TILT\r\n");
            }
        }
        if (!ev.tilt) GPIOA->BSRR = (1<<(1+16));
        prev_tilt = ev.tilt;

        // ===== IMPACT =====
        if (ev.impact && !prev_impact)
        {
            if ((now - last_impact_ts) >= COOLDOWN_IMPACT_MS)
            {
                impact_count++;
                last_impact_ts = now;

                GPIOA->BSRR = (1<<8);

                st7789_fill_rect(120, 70, 100, 20, C_BLACK);
                sprintf(text, "%lu", (unsigned long)impact_count);
                st7789_draw_text_5x7(120, 70, text, C_WHITE, 2, 0, 0);

                HC12_SendString("IMPACT\r\n");
            }
        }
        if (!ev.impact) GPIOA->BSRR = (1<<(8+16));
        prev_impact = ev.impact;
    }
}
