#include <stdint.h>
#ifndef ENCODER_INTERFACE_H
#define ENCODER_INTERFACE_H

#include "DSP2833x_Device.h"

/*
 * SSI master on ENC1/ENC2 (MAX490 CLK out, DATA in).
 * A-SZ35T6Y-21-1-SBG: 21-bit binary, MSB first.
 * Pin mux is in gpio_interface.
 *
 * Instructions: 100 kHz < fclk < 300 kHz. Half-period 2 us -> 250 kHz.
 */

#define ENC_EXTERNAL                       1U
#define ENC_INTERNAL                       0U
#define ENC_CHANNEL_COUNT                  2U
#define ENC_BIT_COUNT                      21U
#define ENC_CLK_HALF_US                    4U      /* low or high; period 4 us */
#define ENC_MAX_RAW_VALUE                  ((1UL << ENC_BIT_COUNT) - 1UL)
#define ENC_DEGREE_FULL_ROTATION           360U
#define ENC_GPIO_LOW                       0U
#define ENC_GPIO_HIGH                      1U

void encoder_init(void);
void encoder_read_task(void);     /* 21-bit word, 0 .. 2097151 */
float encoder_get_data(uint16_t enc_id);
#endif /* ENCODER_INTERFACE_H */
