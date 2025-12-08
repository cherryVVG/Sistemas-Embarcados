#include "hc12.h"
#include "stm32f4xx.h"
#include <string.h>

static void hc12_gpio_init(void) {
    // enable GPIOA
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    // configure PA9 PA10 alternate AF7 for USART1
    GPIOA->MODER &= ~((3U<<(9*2)) | (3U<<(10*2)));
    GPIOA->MODER |=  ((2U<<(9*2)) | (2U<<(10*2)));
    GPIOA->AFR[1] &= ~((0xFU<<((9-8)*4)) | (0xFU<<((10-8)*4)));
    GPIOA->AFR[1] |=  ((7U<<((9-8)*4)) | (7U<<((10-8)*4)));
}

void HC12_Init(uint32_t baud) {
    hc12_gpio_init();
    // enable USART1
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
    // basic USART setup: 8N1, oversampling by 16
    // BRR = SystemCoreClock / baud (approx; APB2 may be prescaled)
    USART1->BRR = SystemCoreClock / baud;
    USART1->CR1 = USART_CR1_TE | USART_CR1_RE;
    USART1->CR1 |= USART_CR1_UE;
}

void HC12_Send(const char *buf, uint32_t len) {
    for (uint32_t i=0;i<len;i++) {
        while (!(USART1->SR & USART_SR_TXE));
        USART1->DR = (uint8_t)buf[i];
    }
    while (!(USART1->SR & USART_SR_TC));
}

void HC12_SendString(const char *s) {
    HC12_Send(s, (uint32_t)strlen(s));
}
