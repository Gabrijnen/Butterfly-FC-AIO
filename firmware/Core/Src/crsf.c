#include "crsf.h"
#include <string.h>
#include <math.h>

#define CRSF_SYNC_BYTE      0xC8
#define CRSF_TYPE_CHANNELS  0x16
#define CRSF_CH_MIN         172.0f
#define CRSF_CH_CENTER      992.0f
#define CRSF_CH_MAX         1811.0f
#define CRSF_DEADBAND       0.03f

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static uint8_t crsf_crc8(const uint8_t *data, uint8_t len) {
    uint8_t crc = 0;
    for (uint8_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t b = 0; b < 8; b++) {
            if (crc & 0x80) {
                crc = (uint8_t)((crc << 1) ^ 0xD5);
            } else {
                crc <<= 1;
            }
        }
    }
    return crc;
}

static void crsf_unpack_channels(CRSF_State_t *crsf, const uint8_t *p) {
    uint16_t *ch = crsf->channels;

    ch[0]  = (uint16_t)(((uint32_t)p[0]       | ((uint32_t)p[1]  << 8)) & 0x07FF);
    ch[1]  = (uint16_t)((((uint32_t)p[1] >> 3) | ((uint32_t)p[2]  << 5)) & 0x07FF);
    ch[2]  = (uint16_t)((((uint32_t)p[2] >> 6) | ((uint32_t)p[3]  << 2) | ((uint32_t)p[4] << 10)) & 0x07FF);
    ch[3]  = (uint16_t)((((uint32_t)p[4] >> 1) | ((uint32_t)p[5]  << 7)) & 0x07FF);
    ch[4]  = (uint16_t)((((uint32_t)p[5] >> 4) | ((uint32_t)p[6]  << 4)) & 0x07FF);
    ch[5]  = (uint16_t)((((uint32_t)p[6] >> 7) | ((uint32_t)p[7]  << 1) | ((uint32_t)p[8] << 9)) & 0x07FF);
    ch[6]  = (uint16_t)((((uint32_t)p[8] >> 2) | ((uint32_t)p[9]  << 6)) & 0x07FF);
    ch[7]  = (uint16_t)((((uint32_t)p[9] >> 5) | ((uint32_t)p[10] << 3)) & 0x07FF);

    const uint8_t *q = &p[11];
    ch[8]  = (uint16_t)(((uint32_t)q[0]       | ((uint32_t)q[1]  << 8)) & 0x07FF);
    ch[9]  = (uint16_t)((((uint32_t)q[1] >> 3) | ((uint32_t)q[2]  << 5)) & 0x07FF);
    ch[10] = (uint16_t)((((uint32_t)q[2] >> 6) | ((uint32_t)q[3]  << 2) | ((uint32_t)q[4] << 10)) & 0x07FF);
    ch[11] = (uint16_t)((((uint32_t)q[4] >> 1) | ((uint32_t)q[5]  << 7)) & 0x07FF);
    ch[12] = (uint16_t)((((uint32_t)q[5] >> 4) | ((uint32_t)q[6]  << 4)) & 0x07FF);
    ch[13] = (uint16_t)((((uint32_t)q[6] >> 7) | ((uint32_t)q[7]  << 1) | ((uint32_t)q[8] << 9)) & 0x07FF);
    ch[14] = (uint16_t)((((uint32_t)q[8] >> 2) | ((uint32_t)q[9]  << 6)) & 0x07FF);
    ch[15] = (uint16_t)((((uint32_t)q[9] >> 5) | ((uint32_t)q[10] << 3)) & 0x07FF);
}

static void crsf_process_byte(CRSF_State_t *crsf, uint8_t b, uint32_t now_ms) {
    if (crsf->frame_idx == 0) {
        if (b == CRSF_SYNC_BYTE) {
            crsf->frame[crsf->frame_idx++] = b;
        }
        return;
    }

    if (crsf->frame_idx == 1) {
        if (b >= 2 && b <= (CRSF_MAX_FRAME_LEN - 2)) {
            crsf->frame[crsf->frame_idx++] = b;
        } else if (b != CRSF_SYNC_BYTE) {
            crsf->frame_idx = 0;
        }
        return;
    }

    crsf->frame[crsf->frame_idx++] = b;
    uint8_t payload_plus_type_crc = crsf->frame[1];
    uint8_t total_len = (uint8_t)(payload_plus_type_crc + 2);

    if (crsf->frame_idx >= total_len) {
        uint8_t calc_crc = crsf_crc8(&crsf->frame[2], (uint8_t)(payload_plus_type_crc - 1));
        uint8_t rx_crc   = crsf->frame[total_len - 1];

        if (calc_crc == rx_crc &&
            crsf->frame[2] == CRSF_TYPE_CHANNELS &&
            payload_plus_type_crc == 24) {
            crsf_unpack_channels(crsf, &crsf->frame[3]);
            crsf->last_frame_ms = now_ms;
            crsf->link_ok = 1;
        }
        crsf->frame_idx = 0;
    }
}

void CRSF_Init(CRSF_State_t *crsf, UART_HandleTypeDef *huart) {
    memset(crsf, 0, sizeof(CRSF_State_t));
    crsf->huart = huart;

    __HAL_UART_CLEAR_FLAG(huart, UART_CLEAR_OREF | UART_CLEAR_NEF | UART_CLEAR_FEF | UART_CLEAR_PEF);
    HAL_UART_Receive_DMA(huart, crsf->dma_buf, CRSF_DMA_BUF_SIZE);

    if (huart->hdmarx != NULL) {
        __HAL_DMA_DISABLE_IT(huart->hdmarx, DMA_IT_HT | DMA_IT_TC);
    }
}

void CRSF_Update(CRSF_State_t *crsf, uint32_t now_ms) {
    if (crsf->huart == NULL || crsf->huart->hdmarx == NULL) {
        return;
    }

    uint16_t write_idx = (uint16_t)(CRSF_DMA_BUF_SIZE - __HAL_DMA_GET_COUNTER(crsf->huart->hdmarx));
    if (write_idx >= CRSF_DMA_BUF_SIZE) {
        write_idx = 0;
    }

    while (crsf->read_idx != write_idx) {
        uint8_t b = crsf->dma_buf[crsf->read_idx++];
        if (crsf->read_idx >= CRSF_DMA_BUF_SIZE) {
            crsf->read_idx = 0;
        }
        crsf_process_byte(crsf, b, now_ms);
    }

    if (crsf->link_ok && (now_ms - crsf->last_frame_ms) > CRSF_TIMEOUT_MS) {
        crsf->link_ok = 0;
    }
}

// Geeft 1 terug als link actief EN CH5 (Arm) hoog staat.
// Standaard ExpressLRS / AETR kanaalvolgorde:
// CH1=Roll, CH2=Pitch, CH3=Throttle, CH4=Yaw, CH5=Arm
uint8_t CRSF_GetFlightInput(const CRSF_State_t *crsf, Flight_Input_t *in) {
    uint8_t armed = (crsf->link_ok && crsf->channels[4] > 1500) ? 1 : 0;

    if (!armed) {
        in->throttle  = 0.0f;
        in->cmd_roll  = 0.0f;
        in->cmd_pitch = 0.0f;
        return 0;
    }

    float roll  = ((float)crsf->channels[0] - CRSF_CH_CENTER) / 819.5f;
    float pitch = ((float)crsf->channels[1] - CRSF_CH_CENTER) / 819.5f;
    float thr   = ((float)crsf->channels[2] - CRSF_CH_MIN) / (CRSF_CH_MAX - CRSF_CH_MIN);

    roll  = clampf(roll,  -1.0f, 1.0f);
    pitch = clampf(pitch, -1.0f, 1.0f);
    thr   = clampf(thr,    0.0f, 1.0f);

    if (fabsf(roll)  < CRSF_DEADBAND) roll  = 0.0f;
    if (fabsf(pitch) < CRSF_DEADBAND) pitch = 0.0f;

    in->throttle  = thr;
    in->cmd_roll  = roll;
    in->cmd_pitch = pitch;
    return 1;
}
