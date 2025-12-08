#ifndef HC12_H
#define HC12_H
#include <stdint.h>

void HC12_Init(uint32_t baud);
void HC12_Send(const char *buf, uint32_t len);
void HC12_SendString(const char *s);

#endif
