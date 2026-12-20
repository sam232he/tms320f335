#ifndef GYRO_INTERFACE_H
#define GYRO_INTERFACE_H

#include <stdint.h>

/*
 * UNO/DUE IMU on SCI_C (DSP_UART_3).
 *
 * Request:  0x45, command, command, 0x46, 0x53
 * Periodic: 'P','D' then streamed 18-byte data frames.
 * Single:   'S','D' then one 18-byte data frame.
 * Axis values are raw signed 16-bit words; temperature is an unsigned
 * raw 16-bit word. Scale them in the application.
 */
typedef struct
{
    int16_t rate_x;
    int16_t rate_y;
    int16_t rate_z;
    int16_t acc_x;
    int16_t acc_y;
    int16_t acc_z;
    uint16_t temperature;
} gyro_sample_t;

void gyro_init(void);
uint16_t gyro_start_periodic(void);
uint16_t gyro_request_data(void);
void gyro_parse_data(void);
const gyro_sample_t *gyro_get(void);

#endif /* GYRO_INTERFACE_H */
