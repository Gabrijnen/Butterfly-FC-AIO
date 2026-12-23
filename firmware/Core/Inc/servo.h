#ifndef INC_SERVO_H_
#define INC_SERVO_H_

#include "main.h"
#include <stdint.h>

#define SERVO_MIN_US     1000
#define SERVO_CENTER_US  1500
#define SERVO_MAX_US     2000

void Servo_Init(TIM_HandleTypeDef *htim);
void Servo_SetPulseUs(TIM_HandleTypeDef *htim, uint32_t channel, uint16_t pulse_us);
void Servo_SetAngle(TIM_HandleTypeDef *htim, uint32_t channel, float angle_deg);

#endif /* INC_SERVO_H_ */
