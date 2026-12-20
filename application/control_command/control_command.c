#include <stdint.h>
#include "control_command.h"
#include "../../driver_interface/sci/sci_interface.h"

#define CONTROL_COMMAND_START       0xAAU
#define CONTROL_COMMAND_SECOND_HEADER 0xBBU
#define CONTROL_COMMAND_FRAME_LEN   7U
#define CONTROL_COMMAND_MODE_POSITION 0U
#define CONTROL_COMMAND_MODE_VELOCITY 1U
#define CONTROL_COMMAND_MODE_OPEN_LOOP 2U
#define CONTROL_COMMAND_MODE_VELOCITY_ENCODER 3U
#define CONTROL_COMMAND_VALUE_SCALE   1.0

static uint16_t control_command_frame[CONTROL_COMMAND_FRAME_LEN];
static uint16_t control_command_state;
static uint16_t control_command_frame_index;

static double control_command_signed16(uint16_t low, uint16_t high)
{
    int32_t value;

    value = (int32_t)low | ((int32_t)high << 8);
    if ((high & 0x80U) != 0U)
    {
        value -= (int32_t)65536;
    }
    return (double)value;
}

void control_command_initialize(void)
{
    control_command_state = 0U;
    control_command_frame_index = 0U;
}

static void control_command_store(control_loop_mode_t mode, double inner,
                                  double outer)
{
    control_loop_parameters_t *parameters;

    parameters = control_loop_parameters();
    parameters->command_mode = mode;
    parameters->command_inner = inner;
    parameters->command_outer = outer;
}

void control_command_update(void)
{
    sci_msg_t message;
    control_loop_mode_t mode;

    /* Idle-task decode: one byte per call; remaining bytes wait for later. */
    if (sci_rx(SCI_B, &message) == 0U)
    {
        return;
    }

    switch (control_command_state)
    {
            case 0U:
                if (message.data == CONTROL_COMMAND_START)
                {
                    control_command_frame[0] = message.data;
                    control_command_frame_index = 1U;
                    control_command_state = 1U;
                }
                break;

            case 1U:
                if (message.data == CONTROL_COMMAND_SECOND_HEADER)
                {
                    control_command_frame[1] = message.data;
                    control_command_frame_index = 2U;
                    control_command_state = 2U;
                }
                else if (message.data != CONTROL_COMMAND_START)
                {
                    control_command_frame_index = 0U;
                    control_command_state = 0U;
                }
                break;

            case 2U:
                if ((message.data == CONTROL_COMMAND_MODE_POSITION) ||
                    (message.data == CONTROL_COMMAND_MODE_VELOCITY) ||
                    (message.data == CONTROL_COMMAND_MODE_OPEN_LOOP) ||
                    (message.data == CONTROL_COMMAND_MODE_VELOCITY_ENCODER))
                {
                    control_command_frame[control_command_frame_index++] =
                        message.data;
                    control_command_state = 3U;
                }
                else
                {
                    control_command_frame_index = 0U;
                    control_command_state = 0U;
                }
                break;

            case 3U:
                control_command_frame[control_command_frame_index++] =
                    message.data;
                if (control_command_frame_index >= CONTROL_COMMAND_FRAME_LEN)
                {
                    switch (control_command_frame[2])
                    {
                        case CONTROL_COMMAND_MODE_POSITION:
                            mode = CONTROL_LOOP_POSITION;
                            break;
                        case CONTROL_COMMAND_MODE_VELOCITY:
                            mode = CONTROL_LOOP_VELOCITY;
                            break;
                        case CONTROL_COMMAND_MODE_OPEN_LOOP:
                            mode = CONTROL_LOOP_OPEN_LOOP;
                            break;
                        case CONTROL_COMMAND_MODE_VELOCITY_ENCODER:
                            mode = CONTROL_LOOP_VELOCITY_ENCODER;
                            break;
                        default:
                            control_command_frame_index = 0U;
                            control_command_state = 0U;
                            break;
                    }
                    if (control_command_frame_index >=
                        CONTROL_COMMAND_FRAME_LEN)
                    {
                        control_command_store(
                            mode,
                            control_command_signed16(control_command_frame[3],
                                                     control_command_frame[4]) /
                            CONTROL_COMMAND_VALUE_SCALE,
                            control_command_signed16(control_command_frame[5],
                                                     control_command_frame[6]) /
                            CONTROL_COMMAND_VALUE_SCALE);
                    }
                    control_command_frame_index = 0U;
                    control_command_state = 0U;
                }
                break;

            default:
                control_command_frame_index = 0U;
                control_command_state = 0U;
                break;
    }
}

control_loop_mode_t control_command_mode(void)
{
    return control_loop_parameters()->command_mode;
}

double control_command_inner_angle(void)
{
    return control_loop_parameters()->command_inner;
}

double control_command_outer_angle(void)
{
    return control_loop_parameters()->command_outer;
}
