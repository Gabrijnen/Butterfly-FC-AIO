#ifndef INC_IMU_H_
#define INC_IMU_H_

#include "main.h"
#include <stdint.h>

typedef struct {
    // Hoeken in graden (gefilterd: accel + gyro)
    float roll;
    float pitch;

    // Draaisnelheden in graden/seconde (dps)
    float roll_rate;
    float pitch_rate;
    float yaw_rate;

    // Interne gyro-offsets (worden bij opstarten bepaald)
    float gx_bias;
    float gy_bias;
    float gz_bias;
} IMU_Data_t;

// Initialiseer Tokmas ICM-42688-P en kalibreer gyro-offset (houd bordje 0,5s stil)
uint8_t IMU_Init(SPI_HandleTypeDef *hspi, IMU_Data_t *imu);

// Lees accel + gyro uit en update Roll/Pitch (dt = tijd sinds vorige update in seconden)
void IMU_Update(SPI_HandleTypeDef *hspi, IMU_Data_t *imu, float dt);

#endif /* INC_IMU_H_ */
