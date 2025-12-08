#ifndef EVENTS_H
#define EVENTS_H

#include <stdint.h>
#include "mpu6050.h"
#include "hc_sr04.h"

typedef struct {
    uint8_t shake;  // Usado para FREIO BRUSCO
    uint8_t tilt;   // Usado para CURVA ACENTUADA
    uint8_t impact; // Usado para BATIDA/IMPACTO (Ultrassom + Acelerômetro)
} event_t;

// PROTÓTIPO CORRIGIDO: Agora recebe o valor 'distance_cm'
void detect_events(const mpu6050_raw_t *imu, float distance_cm, event_t *ev);

#endif