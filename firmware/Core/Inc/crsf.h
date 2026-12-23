#ifndef INC_CRSF_H_
#define INC_CRSF_H_

#include "main.h"
#include "flight.h"
#include <stdint.h>

#define CRSF_DMA_BUF_SIZE   256
#define CRSF_MAX_FRAME_LEN  64
#define CRSF_TIMEOUT_MS     500   // Failsafe als >0,5s geen geldig pakket

typedef struct {
    UART_HandleTypeDef *huart;
    uint8_t  dma_buf[CRSF_DMA_BUF_SIZE];
    uint16_t read_idx;

    // Frame-parser
    uint8_t  frame[CRSF_MAX_FRAME_LEN];
    uint8_t  frame_idx;

    // Uitgepakte 11-bit kanalen (172 = min, 992 = midden, 1811 = max)
    uint16_t channels[16];

    // Linkstatus
    uint32_t last_frame_ms;
    uint8_t  link_ok;
} CRSF_State_t;

void CRSF_Init(CRSF_State_t *crsf, UART_HandleTypeDef *huart);
void CRSF_Update(CRSF_State_t *crsf, uint32_t now_ms);
uint8_t CRSF_GetFlightInput(const CRSF_State_t *crsf, Flight_Input_t *in);

#endif /* INC_CRSF_H_ */
