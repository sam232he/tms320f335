#include <stdint.h>

#include "current_sensor_interface.h"
#include "../adc/adc_interface.h"

static adc_ch_t current_sensor_adc_channel(current_sensor_t sensor)
{
    if (sensor == CURRENT_SENSOR_2)
    {
        return (ADC_CH_B0);
    }
    return (ADC_CH_A0);
}

static uint16_t current_sensor_read_adc(current_sensor_t sensor)
{
    return (adc_read(current_sensor_adc_channel(sensor)));
}

static float current_sensor_read_voltage(current_sensor_t sensor)
{
    return (adc_pin_voltage(current_sensor_read_adc(sensor)));
}

uint16_t current_sensor_read_milliamps(current_sensor_t sensor)
{
    float current_amps;
    float voltage;
    float milliamps;

    voltage = current_sensor_read_voltage(sensor);
    current_amps = (voltage - CURRENT_SENSOR_ZERO_CURRENT_V) /
                   CURRENT_SENSOR_SENSITIVITY_V_PER_A;
    if (current_amps < 0.0f)
    {
        current_amps = -current_amps;
    }

    milliamps = current_amps * CURRENT_SENSOR_MILLIAMPS_PER_AMP;
    if (milliamps >= 65535.0f)
    {
        return (65535U);
    }
    return ((uint16_t)(milliamps + 0.5f));
}
