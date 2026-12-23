#include "servo.h"

void Servo_Init(TIM_HandleTypeDef *htim) {
    // Zet beide kanalen eerst veilig op 1500 us (middenstand)
    __HAL_TIM_SET_COMPARE(htim, TIM_CHANNEL_1, SERVO_CENTER_US);
    __HAL_TIM_SET_COMPARE(htim, TIM_CHANNEL_2, SERVO_CENTER_US);

    HAL_TIM_PWM_Start(htim, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(htim, TIM_CHANNEL_2);
}

void Servo_SetPulseUs(TIM_HandleTypeDef *htim, uint32_t channel, uint16_t pulse_us) {
    if (pulse_us < SERVO_MIN_US) pulse_us = SERVO_MIN_US;
    if (pulse_us > SERVO_MAX_US) pulse_us = SERVO_MAX_US;
    __HAL_TIM_SET_COMPARE(htim, channel, pulse_us);
}

// angle_deg tussen -90.0 (1000 us) en +90.0 (2000 us), 0.0 = midden (1500 us)
void Servo_SetAngle(TIM_HandleTypeDef *htim, uint32_t channel, float angle_deg) {
    if (angle_deg < -90.0f) angle_deg = -90.0f;
    if (angle_deg >  90.0f) angle_deg =  90.0f;

    uint16_t pulse = (uint16_t)(SERVO_CENTER_US + (angle_deg / 90.0f) * 500.0f);
    Servo_SetPulseUs(htim, channel, pulse);
}
