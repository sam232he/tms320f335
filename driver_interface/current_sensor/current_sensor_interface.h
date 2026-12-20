#ifndef CURRENT_SENSOR_INTERFACE_H
#define CURRENT_SENSOR_INTERFACE_H

/*
 * ACS711ELCTR-12AB-T sensors are powered from 3.3 V and connected directly
 * to the 0..3 V F28335 ADC inputs. These are nominal datasheet values;
 * per-sensor zero-current calibration can improve accuracy.
 */
#define CURRENT_SENSOR_ADC_VREF_V             3.0F
#define CURRENT_SENSOR_ADC_COUNTS             4096.0F
#define CURRENT_SENSOR_ZERO_CURRENT_V         1.65F
#define CURRENT_SENSOR_SENSITIVITY_V_PER_A    0.110F
#define CURRENT_SENSOR_MILLIAMPS_PER_AMP      1000.0F

typedef enum
{
    CURRENT_SENSOR_1 = 0U, /* ADCINA0 / A0, fault GPIO29 */
    CURRENT_SENSOR_2 = 1U  /* ADCINB0 / B0, fault GPIO30 */
} current_sensor_t;

/* Return the selected sensor's absolute current magnitude in milliamps. */
uint16_t current_sensor_read_milliamps(current_sensor_t sensor);

#endif /* CURRENT_SENSOR_INTERFACE_H */
