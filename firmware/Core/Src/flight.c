#include "flight.h"
#include <math.h>

#define TWO_PI 6.2831853f

static float clampf(float val, float min_v, float max_v) {
    if (val < min_v) return min_v;
    if (val > max_v) return max_v;
    return val;
}

void Flight_Init(Flight_State_t *state) {
    state->left_deg  = GLIDE_DIHEDRAL_DEG * SERVO_LEFT_DIR;
    state->right_deg = GLIDE_DIHEDRAL_DEG * SERVO_RIGHT_DIR;
    state->phase     = 0.0f;
}

void Flight_Update(Flight_State_t *state, const Flight_Input_t *in, const IMU_Data_t *imu, float dt) {
    // 1. Combineer stick-input met IMU-stabilisatie
    float pitch_mix = (in->cmd_pitch * 20.0f) - (imu->pitch * STAB_PITCH_GAIN);
    float roll_mix  = (in->cmd_roll  * 20.0f) - (imu->roll  * STAB_ROLL_GAIN);

    float left_wing  = 0.0f;
    float right_wing = 0.0f;

    if (in->throttle < 0.05f) {
        // --- ZWEEFMODUS ---
        // Vleugels stil in V-stelling + pitch/roll correctie
        state->phase = 0.0f;
        left_wing  = GLIDE_DIHEDRAL_DEG + pitch_mix + roll_mix;
        right_wing = GLIDE_DIHEDRAL_DEG + pitch_mix - roll_mix;
    } else {
        // --- KLAPMODUS ---
        float freq = FLAP_FREQ_MIN_HZ + in->throttle * (FLAP_FREQ_MAX_HZ - FLAP_FREQ_MIN_HZ);
        state->phase += TWO_PI * freq * dt;
        if (state->phase >= TWO_PI) {
            state->phase -= TWO_PI;
        }

        float wave = sinf(state->phase);

        // Sturen tijdens klapperen: differentiële amplitude (max ±40% verschil)
        float diff = clampf(roll_mix / 50.0f, -0.4f, 0.4f);
        float amp_left  = FLAP_AMPLITUDE_DEG * (1.0f + diff);
        float amp_right = FLAP_AMPLITUDE_DEG * (1.0f - diff);

        // Basisslag + pitch-offset op het middelpunt
        left_wing  = (amp_left  * wave) + pitch_mix;
        right_wing = (amp_right * wave) + pitch_mix;
    }

    // 2. Mechanische begrenzing & spiegeling toepassen
    left_wing  = clampf(left_wing,  -SERVO_LIMIT_DEG, SERVO_LIMIT_DEG);
    right_wing = clampf(right_wing, -SERVO_LIMIT_DEG, SERVO_LIMIT_DEG);

    state->left_deg  = left_wing  * SERVO_LEFT_DIR;
    state->right_deg = right_wing * SERVO_RIGHT_DIR;
}
