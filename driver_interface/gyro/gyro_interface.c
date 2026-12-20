#include <stdint.h>
#include "gyro_interface.h"
#include "sci_interface.h"

#define GYRO_FRAME_START        0x53U
#define GYRO_FRAME_MARKER_1     0x46U
#define GYRO_FRAME_MARKER_2     0x45U
#define GYRO_DATA_FRAME_ID      0x01U
#define GYRO_DATA_FRAME_LEN     15U
#define GYRO_COMMAND_FRAME_LEN  5U

gyro_sample_t gyro_latest_sample;
static uint16_t gyro_rx_frame[GYRO_DATA_FRAME_LEN];

static uint16_t gyro_u16_le(const uint16_t *frame)
{
    return ((uint16_t) (frame[1] | (uint16_t) (frame[0] << 8)));
}

static int16_t gyro_i16_le(const uint16_t *frame)
{
    uint16_t raw;
    int32_t value;

    raw = gyro_u16_le(frame);
    value = (int32_t)raw;
    if ((raw & 0x8000U) != 0U)
    {
        value -= 65536L;
    }
    return ((int16_t)value);
}

static void gyro_decode_frame(const uint16_t *frame)
{

    gyro_latest_sample.rate_z = gyro_i16_le(&frame[0]);
    gyro_latest_sample.rate_y = gyro_i16_le(&frame[2]) * (-1);
    gyro_latest_sample.rate_x = gyro_i16_le(&frame[4]) * (-1);
    gyro_latest_sample.acc_x = gyro_i16_le(&frame[6]);
    gyro_latest_sample.acc_y = gyro_i16_le(&frame[8]);
    gyro_latest_sample.acc_z = gyro_i16_le(&frame[10]);
    gyro_latest_sample.temperature = gyro_u16_le(&frame[12]);
}

void gyro_init(void)
{
    gyro_latest_sample.rate_x = 0U;
    gyro_latest_sample.rate_y = 0U;
    gyro_latest_sample.rate_z = 0U;
    gyro_latest_sample.acc_x = 0U;
    gyro_latest_sample.acc_y = 0U;
    gyro_latest_sample.acc_z = 0U;
    gyro_latest_sample.temperature = 0U;
}

static uint16_t gyro_send_command(uint16_t command, uint16_t data)
{
    uint16_t frame[GYRO_COMMAND_FRAME_LEN];

    frame[0] = GYRO_FRAME_START;
    frame[1] = GYRO_FRAME_MARKER_1;
    frame[2] = command;
    frame[3] = data;
    frame[4] = GYRO_FRAME_MARKER_2;
    return (sci_tx_bytes(SCI_C, frame, GYRO_COMMAND_FRAME_LEN));
}

uint16_t gyro_start_periodic(void)
{
    return (gyro_send_command((uint16_t) 'D', (uint16_t) 'P'));
}

uint16_t gyro_request_data(void)
{
    return (gyro_send_command((uint16_t) 'D', (uint16_t) 'S'));
}

static uint16_t gyro_crc_check(uint16_t *frame)
{
    uint16_t init_xor = 0x14U;
    uint16_t result = 0;
    uint16_t i = 0;
    for (i = 0; i < 14; ++i)
    {
        init_xor ^= frame[i];
    }
    if (init_xor == frame[14])
    {
        result = 1U;
    }
    else
    {
        result = 0U;
    }
    return (result);
}

void gyro_parse_data(void)
{
    sci_msg_t message;
    static uint16_t gyro_state = 0U;
    static uint16_t gyro_frame_index = 0U;

    if (sci_rx(SCI_C, &message) == 0U)
    {
        return;
    }

    switch (gyro_state)
    {
    case 0U:
        if (message.data == GYRO_FRAME_START)
        {
            gyro_state = 1U;
            gyro_frame_index = 0U;
        }
        break;

    case 1U:
        if (message.data == GYRO_FRAME_MARKER_1)
        {
            gyro_state = 2U;
            gyro_frame_index = 0U;
        }
        else if (message.data != GYRO_FRAME_START)
        {
            gyro_state = 0U;
            gyro_frame_index = 0U;
        }
        break;

    case 2U:
        if (message.data == 1)
        {
            gyro_state = 3U;
            gyro_frame_index = 0U;
        }
        else
        {
            gyro_frame_index = 0U;
            gyro_state = 0U;
        }
        break;

    case 3U:
        gyro_rx_frame[gyro_frame_index++] = message.data;
        if (gyro_frame_index >= GYRO_DATA_FRAME_LEN)
        {
            if (gyro_crc_check(gyro_rx_frame))
            {
                gyro_decode_frame(gyro_rx_frame);
                gyro_frame_index = 0U;
                gyro_state = 0U;
            }
            else
            {

                gyro_frame_index = 0U;
                gyro_state = 0U;
            }
        }
        else
        {
            /* do  nothing */
        }
        break;

    default:
        gyro_frame_index = 0U;
        gyro_state = 0U;
        break;
    }

//    gyro_drop_oldest_byte();
}

const gyro_sample_t* gyro_get(void)
{
    return (&gyro_latest_sample);
}
