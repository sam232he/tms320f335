#include "application_initialize.h"
#include "../ControlLoop/control_loop.h"
#include "../control_command/control_command.h"
#include "../telemetry/telemetry.h"
#include "../sci_test/sci_test.h"
#include "../../driver_interface/drive/drive_interface.h"
#include "../../driver_interface/gyro/gyro_interface.h"
#include "../../driver_interface/timer/timer_interface.h"

#define APPLICATION_CONTROL_PERIOD_MS  1UL
#define APPLICATION_PWM_ZERO_DUTY      50U
#define APPLICATION_GYRO_RETRY_MS      20UL

static uint16_t gyro_start_pending;
static uint32_t gyro_start_last_attempt_tick;

void application_initialize(void)
{
    control_loop_initialize();
    control_command_initialize();
    telemetry_init();
    sci_test_initialize();
    gyro_init();
    gyro_start_pending = 1U;
    gyro_start_last_attempt_tick = timer_tick();
    if (gyro_start_periodic() != 0U)
    {
        gyro_start_pending = 0U;
    }
}

void application_service_pending_commands(void)
{
    uint32_t now;

    if (gyro_start_pending == 0U)
    {
        return;
    }

    now = timer_tick();
    if ((now - gyro_start_last_attempt_tick) < APPLICATION_GYRO_RETRY_MS)
    {
        return;
    }

    gyro_start_last_attempt_tick = now;
    if (gyro_start_periodic() != 0U)
    {
        gyro_start_pending = 0U;
    }
}

void application_motor_control(void)
{
    static uint32_t last_tick = 0UL;

    uint32_t now;
    control_loop_output_t output;

    now = timer_tick();
    if ((now - last_tick) < APPLICATION_CONTROL_PERIOD_MS)
    {
        return;
    }
    last_tick = now;

    if (drive_fault() != 0U)
    {
        drive_set_duty(DRIVE_1, APPLICATION_PWM_ZERO_DUTY);
        drive_set_duty(DRIVE_2, APPLICATION_PWM_ZERO_DUTY);
        (void)drive_disable();
        return;
    }

    control_loop_run(CONTROL_LOOP_POSITION, 0U);
    control_loop_output(&output);
    (void)drive_enable();
    drive_set_duty(DRIVE_1, output.pwm_duty[0]);
    drive_set_duty(DRIVE_2, output.pwm_duty[1]);
}
