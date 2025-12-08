#ifndef HC_SR04_H
#define HC_SR04_H
#include <stdint.h>

void HC_SR04_Init(void);
float HC_SR04_GetDistance_cm(void);
uint32_t HC_SR04_LastPulse_us(void);

#endif
