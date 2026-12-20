#include <stdint.h>
#include "motor_test.h"
#include "../../driver_interface/timer/timer_interface.h"

volatile motor_t motor1 = { MOTOR_IDLE, 0U, MOTOR_TEST_CENTER };
volatile motor_t motor2 = { MOTOR_IDLE, 0U, MOTOR_TEST_CENTER };
volatile uint16_t motor_test_rst_ab;
volatile uint16_t motor_test_fault;
volatile uint16_t motor_test_otw;

static uint32_t motor_test_step_tick;

static uint16_t motor_test_map(motor_dir_e dir, uint16_t mag)
{
    uint16_t delta;

    if (dir == MOTOR_IDLE)
    {
        return MOTOR_TEST_CENTER;
    }

    /* 0 -> 0, 1 -> 1, 100 -> 50 so FORWARD 100 = 100% PWM. */
    delta = (uint16_t)(((uint32_t)mag * 50UL + 50UL) / 100UL);
    if (delta > 50U)
    {
        delta = 50U;
    }
    if (dir == MOTOR_FORWARD)
    {
        return (uint16_t)(MOTOR_TEST_CENTER + delta);
    }
    return (uint16_t)(MOTOR_TEST_CENTER - delta);
}

/* 50% PWM on both = near-zero H-bridge voltage (still switching). */
static void motor_test_set_zero_voltage(void)
{
    motor1.pwm = MOTOR_TEST_CENTER;
    motor2.pwm = MOTOR_TEST_CENTER;
    drive_set_duty(DRIVE_1, motor1.pwm);
    drive_set_duty(DRIVE_2, motor2.pwm);
}

static void motor1_update(void)
{
    uint16_t tgt;

    tgt = motor_test_map(motor1.dir, motor1.duty);

    if (motor1.dir != MOTOR_IDLE)
    {
        motor1.pwm = tgt;
    }
    else
    {
        motor1.pwm = MOTOR_TEST_CENTER;
    }

    drive_set_duty(DRIVE_1, motor1.pwm);
}

static void motor2_update(void)
{
    uint16_t tgt;

        tgt = motor_test_map(motor2.dir, motor2.duty);

        if (motor2.dir != MOTOR_IDLE)
        {
            motor2.pwm = tgt;
        }
        else
        {
            motor2.pwm = MOTOR_TEST_CENTER;
        }

        drive_set_duty(DRIVE_2, motor2.pwm);
}

void motor_test(void)
{
    uint32_t now;

    motor_test_fault = drive_fault();
    motor_test_otw = drive_otw();

    if ((motor_test_fault != 0U) &&
        ((motor1.dir != MOTOR_IDLE) || (motor2.dir != MOTOR_IDLE)))
    {
        motor1.dir = MOTOR_IDLE;
        motor2.dir = MOTOR_IDLE;
        motor_test_set_zero_voltage();
        drive_disable();
        return;
    }else{
        if((motor1.dir != MOTOR_IDLE) || (motor2.dir != MOTOR_IDLE)){
            drive_enable();
        }else{
            drive_disable();
        }
    }

    now = timer_tick();
    if ((now - motor_test_step_tick) < MOTOR_TEST_STEP_MS)
    {
        return;
    }
    motor_test_step_tick = now;
    motor1_update();
    motor2_update();
}
