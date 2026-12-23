#include "imu.h"
#include <string.h>
#include <math.h>

#define IMU_CS_LOW()   HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET)
#define IMU_CS_HIGH()  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET)

#define RAD_TO_DEG     57.2957795f
#define ACCEL_SENS     8192.0f  // ±4g
#define GYRO_SENS      65.5f    // ±500 dps
#define COMP_ALPHA     0.98f    // 98% gyro (snel), 2% accel (corrigeert drift)

static void IMU_WriteReg(SPI_HandleTypeDef *hspi, uint8_t reg, uint8_t val) {
    uint8_t tx[2] = { (uint8_t)(reg & 0x7F), val };
    uint8_t rx[2] = { 0 };
    IMU_CS_LOW();
    HAL_SPI_TransmitReceive(hspi, tx, rx, 2, 100);
    IMU_CS_HIGH();
}

static void IMU_ReadRegs(SPI_HandleTypeDef *hspi, uint8_t reg, uint8_t *buf, uint16_t len) {
    uint8_t tx[16] = { 0 };
    uint8_t rx[16] = { 0 };
    tx[0] = (uint8_t)(reg | 0x80);

    IMU_CS_LOW();
    HAL_SPI_TransmitReceive(hspi, tx, rx, len + 1, 100);
    IMU_CS_HIGH();

    memcpy(buf, &rx[1], len);
}

uint8_t IMU_Init(SPI_HandleTypeDef *hspi, IMU_Data_t *imu) {
    memset(imu, 0, sizeof(IMU_Data_t));
    HAL_Delay(350); // Tokmas start-up time

    // 1. Officiële Tokmas opstartsequentie
    IMU_WriteReg(hspi, 0x7F, 0x00);
    IMU_WriteReg(hspi, 0x2B, 0x01);
    IMU_WriteReg(hspi, 0x00, 0x73); // SoftReset
    HAL_Delay(100);

    IMU_WriteReg(hspi, 0x7F, 0x01); // Page 2
    IMU_WriteReg(hspi, 0x51, 0x6B);
    IMU_WriteReg(hspi, 0x51, 0x68);
    IMU_WriteReg(hspi, 0x7F, 0x00); // Terug naar Page 1

    // 2. Normal mode, Accel ±4g (880Hz), Gyro ±500dps (880Hz)
    IMU_WriteReg(hspi, 0x30, 0x00);
    IMU_WriteReg(hspi, 0x21, 0x10);
    IMU_WriteReg(hspi, 0x24, 0x40);
    HAL_Delay(50);

    uint8_t chip_id = 0;
    IMU_ReadRegs(hspi, 0x1F, &chip_id, 1);

    // 3. Korte gyro-bias kalibratie (50 samples = ~0,25s stilhouden)
    float sum_gx = 0, sum_gy = 0, sum_gz = 0;
    for (int i = 0; i < 50; i++) {
        uint8_t raw[6] = { 0 };
        IMU_ReadRegs(hspi, 0x06, raw, 6);
        sum_gx += (float)(int16_t)((raw[1] << 8) | raw[0]) / GYRO_SENS;
        sum_gy += (float)(int16_t)((raw[3] << 8) | raw[2]) / GYRO_SENS;
        sum_gz += (float)(int16_t)((raw[5] << 8) | raw[4]) / GYRO_SENS;
        HAL_Delay(5);
    }
    imu->gx_bias = sum_gx / 50.0f;
    imu->gy_bias = sum_gy / 50.0f;
    imu->gz_bias = sum_gz / 50.0f;

    return chip_id; // Moet 0xA1 zijn
}

void IMU_Update(SPI_HandleTypeDef *hspi, IMU_Data_t *imu, float dt) {
    uint8_t raw[12] = { 0 };
    // Lees in één burst 0x00 t/m 0x0B (Accel 6 bytes + Gyro 6 bytes)
    IMU_ReadRegs(hspi, 0x00, raw, 12);

    float ax = (float)(int16_t)((raw[1]  << 8) | raw[0])  / ACCEL_SENS;
    float ay = (float)(int16_t)((raw[3]  << 8) | raw[2])  / ACCEL_SENS;
    float az = (float)(int16_t)((raw[5]  << 8) | raw[4])  / ACCEL_SENS;

    float gx = ((float)(int16_t)((raw[7]  << 8) | raw[6])  / GYRO_SENS) - imu->gx_bias;
    float gy = ((float)(int16_t)((raw[9]  << 8) | raw[8])  / GYRO_SENS) - imu->gy_bias;
    float gz = ((float)(int16_t)((raw[11] << 8) | raw[10]) / GYRO_SENS) - imu->gz_bias;

    // Assen gekoppeld aan jouw PCB-oriëntatie
    imu->pitch_rate = gx;
    imu->roll_rate  = gy;
    imu->yaw_rate   = gz;

    float accel_roll  = atan2f(-ax, az) * RAD_TO_DEG;
    float accel_pitch = atan2f(ay, sqrtf(ax * ax + az * az)) * RAD_TO_DEG;

    // Complementair filter: snelle gyro + stabiele accel
    imu->roll  = COMP_ALPHA * (imu->roll  + imu->roll_rate  * dt) + (1.0f - COMP_ALPHA) * accel_roll;
    imu->pitch = COMP_ALPHA * (imu->pitch + imu->pitch_rate * dt) + (1.0f - COMP_ALPHA) * accel_pitch;
}
