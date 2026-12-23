#ifndef INC_FLIGHT_H_
#define INC_FLIGHT_H_

#include "imu.h"

// --- Afstelparameters (pas aan op jouw mechaniek) ---
#define FLAP_FREQ_MIN_HZ     2.0f   // Klapfrequentie bij minimaal gas
#define FLAP_FREQ_MAX_HZ     6.0f   // Klapfrequentie bij vol gas
#define FLAP_AMPLITUDE_DEG   35.0f  // Basis uitslag omhoog/omlaag (±35°)
#define GLIDE_DIHEDRAL_DEG   15.0f  // Vleugelstand tijdens zweven (gas = 0)

#define SERVO_LIMIT_DEG      55.0f  // Harde mechanische begrenzing

// Richting per servo (1.0f of -1.0f). Omdat servo's gespiegeld zitten
// is er meestal één -1.0f zodat "+" voor beide vleugels OMHOOG is.
#define SERVO_LEFT_DIR       1.0f
#define SERVO_RIGHT_DIR     -1.0f

// IMU stabilisatie-sterkte (zet op 0.0f om uit te schakelen)
#define STAB_ROLL_GAIN       0.4f
#define STAB_PITCH_GAIN      0.4f

typedef struct {
    float throttle;   // 0.0 (zweven) tot 1.0 (vol gas)
    float cmd_roll;   // -1.0 (links) tot +1.0 (rechts)
    float cmd_pitch;  // -1.0 (neus omlaag) tot +1.0 (neus omhoog)
} Flight_Input_t;

typedef struct {
    float left_deg;   // Uitsturing voor TIM_CHANNEL_1 (PB4)
    float right_deg;  // Uitsturing voor TIM_CHANNEL_2 (PB5)
    float phase;      // Interne sinus-fase (0 tot 2*PI)
} Flight_State_t;

void Flight_Init(Flight_State_t *state);
void Flight_Update(Flight_State_t *state, const Flight_Input_t *in, const IMU_Data_t *imu, float dt);

#endif /* INC_FLIGHT_H_ */
