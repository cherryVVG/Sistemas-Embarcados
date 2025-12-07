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

static uint32_t event_counter = 0;

int main(void)
{
    // Inicialização
    delay_init();
    serial_stdio_init(115200); 
    ST7789_Init();
    ST7789_FillScreen(ST7789_WHITE);

    HC12_Init(9600);

    i2c1_init_100k(42000000);   // APB1 = 42MHz
    mpu6050_init();

    HC_SR04_Init();

    // LEDs
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    GPIOA->MODER |= (1<<(0*2)) | (1<<(1*2)) | (1<<(8*2));  

    // Botão PC13
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
    GPIOC->MODER &= ~(3<<(13*2));

    char buf[64];

    uint32_t tempo_ultra=0;
    uint32_t tempo_ac=0;

    for(;;)
    {
        uint32_t agora = millis();

        if (agora - tempo_ultra >= 50){
            float dist = HC_SR04_GetDistance_cm();
            // printf("////");
            printf("%.2f", dist);
            tempo_ultra = agora;
        }

        if (agora - tempo_ac >= 20){
            // Leitura sensores
            mpu6050_raw_t imu;
            mpu6050_read_all(&imu);

            float dist = HC_SR04_GetDistance_cm();

            // Eventos
            event_t ev;
            detect_events(&imu, dist, &ev);

            uint8_t event_detected = ev.shake || ev.tilt || ev.impact;

            if (event_detected)
            {
                event_counter++;

                if (ev.shake)  GPIOA->BSRR = (1<<0);
                if (ev.tilt)   GPIOA->BSRR = (1<<1);
                if (ev.impact) GPIOA->BSRR = (1<<8);

                snprintf(buf, sizeof(buf),
                    "EV:%lu AX:%.2fg GZ:%.1f D:%.1f\r\n",
                    (unsigned long)event_counter,
                    mpu6050_accel_g(imu.ax),
                    mpu6050_gyro_dps(imu.gz),
                    dist
                );
                HC12_SendString(buf);
            }
            else
            {
                GPIOA->BSRR = (1<<(0+16)) | (1<<(1+16)) | (1<<(8+16));
            }

            // EXIBIÇÃO NO DISPLAY CORRIGIDA
            ST7789_FillRect(0, 0, 240, 40, ST7789_BLACK); // limpar área superior

            ST7789_SetCursor(10, 10);
            snprintf(buf, sizeof(buf), "AX: %.2fg GZ: %.1f",
                    mpu6050_accel_g(imu.ax),
                    mpu6050_gyro_dps(imu.gz));
            ST7789_WriteString(buf, Font_11x18, ST7789_WHITE);

            ST7789_SetCursor(10, 30);
            snprintf(buf, sizeof(buf), "Dist: %.1f cm", dist);
            ST7789_WriteString(buf, Font_11x18, ST7789_WHITE);
            tempo_ac = agora;
        }

            
    }
}
