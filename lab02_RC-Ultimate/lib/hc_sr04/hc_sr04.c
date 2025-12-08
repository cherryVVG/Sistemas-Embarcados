#include "hc_sr04.h"
#include "stm32f4xx.h"

#define TRIG_PIN  (1U<<2) // PA2
#define ECHO_PIN  (1U<<3) // PA3

static volatile uint32_t last_pulse_us = 0;

static inline uint32_t micros(void) {
    // habilitar DWT->CYCCNT antes de usar (feito em ST init below)
    return DWT->CYCCNT / (SystemCoreClock/1000000U);
}

void HC_SR04_Init(void) {
    // habilita GPIOA
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    // TRIG PA2 output
    GPIOA->MODER &= ~(3U<<(2*2));
    GPIOA->MODER |=  (1U<<(2*2));
    // ECHO PA3 input
    GPIOA->MODER &= ~(3U<<(3*2));
    // ensure DWT enabled
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

float HC_SR04_GetDistance_cm(void) {
    // trigger 10us pulse
    GPIOA->BSRR = TRIG_PIN; // set
    uint32_t t0 = micros();
    while (micros() - t0 < 10U);
    GPIOA->BSRR = (TRIG_PIN<<16); // reset

    // wait for echo rising
    uint32_t timeout = micros() + 30000U; // 30ms
    while ((GPIOA->IDR & ECHO_PIN) == 0) {
        if (micros() > timeout) return -1.0f;
    }
    uint32_t t_start = micros();
    // wait for echo falling
    while ((GPIOA->IDR & ECHO_PIN) != 0) {
        if (micros() - t_start > 30000U) break;
    }
    uint32_t t_end = micros();
    uint32_t dt = t_end - t_start;
    last_pulse_us = dt;
    float dist = (dt * 0.0343f) / 2.0f;
    return dist;
}

uint32_t HC_SR04_LastPulse_us(void) {
    return last_pulse_us;
}
