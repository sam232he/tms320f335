/**
 * main.c
 */
#include "driver_interface/init/init_interface.h"
#include "application/application_init/application_initialize.h"
#include "can_send.h"
#include "application/adc_test/adc_test.h"
#include "gpio_test.h"
#include "sci_test.h"
#include "eeprom_test.h"
#include "encoder_test.h"
#include "motor_test.h"
#include "pwm_test.h"
#include "application/telemetry/telemetry.h"
#include "application/control_command/control_command.h"
#include "driver_interface/gyro/gyro_interface.h"

volatile Uint16 eeprom_test_run = 0;
uint16_t start_gyro = 0U;

int main(void)
{
    system_init();
    application_initialize();

    for (;;)
    {
        encoder_read_task();
        control_command_update();
        gyro_parse_data();
        application_service_pending_commands();
//        can_test();
//        adc_test();
        gpio_test();
//        sci_test();
//        pwm_test();
        (void) telemetry_update();
//        motor_test();
        /* Uncomment when using closed-loop motor control instead of tests: */
         application_motor_control();

        if (eeprom_test_run != 0U)
        {
            eeprom_test_run = 0U;
            eeprom_test();
        }
    }
}
