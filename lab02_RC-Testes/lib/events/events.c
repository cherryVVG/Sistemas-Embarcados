#include "events.h"
#include "mpu6050.h"
#include <math.h>   // Incluir <math.h> para fabsf, sqrtf, e para garantir acesso

// Define o limite de distância para detecção de batida
#define THRESHOLD_IMPACTO_DIST 10.0f  // Exemplo: 10.0 cm

// Variável estática para armazenar a leitura anterior da distância
static float previous_distance_cm = 1000.0f; // Inicializado com um valor alto

// A função AGORA DEVE receber 'distance_cm' (float)
// O protótipo em events.h também deve ser atualizado para:
// void detect_events(const mpu6050_raw_t *imu, float distance_cm, event_t *ev);
void detect_events(const mpu6050_raw_t *imu, float distance_cm, event_t *ev){
    // Converte valores (mantidos para shake/tilt/impacto original, caso você os utilize)
    float ax = mpu6050_accel_g(imu->ax);
    float ay = mpu6050_accel_g(imu->ay);
    float az = mpu6050_accel_g(imu->az);

    float gx = mpu6050_gyro_dps(imu->gx);
    float gy = mpu6050_gyro_dps(imu->gy);
    float gz = mpu6050_gyro_dps(imu->gz);

    // Limpa eventos
    ev->shake = 0;
    ev->tilt = 0;
    ev->impact = 0;

    // Detecta agitação (shake) - MANTIDO
    if (fabsf(gx) > 150 || fabsf(gy) > 150 || fabsf(gz) > 150)
        ev->shake = 1;

    // Detecta inclinação (tilt) - MANTIDO
    float tilt_mag = sqrtf(ax*ax + ay*ay);
    if (tilt_mag > 0.4f)
        ev->tilt = 1;

    // --- Detecta impacto forte (AGORA SOMENTE ULTRASSOM) ---

    // Condição de Batida:
    // 1. O valor anterior era maior que o limite (não estava batido)
    // 2. O valor atual é menor ou igual ao limite (acabou de bater/chegar perto)
    if (previous_distance_cm > THRESHOLD_IMPACTO_DIST && distance_cm <= THRESHOLD_IMPACTO_DIST) {
        // Condição de segurança: Ignorar leituras que são erro (ex: 0 cm)
        if (distance_cm > 1.0f) {
            ev->impact = 1;
        }
    }

    // ATUALIZAÇÃO: Armazena a distância atual para ser usada como "anterior" no próximo ciclo.
    previous_distance_cm = distance_cm;
}