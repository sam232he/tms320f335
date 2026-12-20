#include "velocity_encoder_generated.h"
#include <math.h>
#include <string.h>

#define VELOCITY_ENCODER_PI 3.1415926535897931
#define VELOCITY_ENCODER_BUFFER_LENGTH 256

typedef struct
{
    velocity_encoder_output_t output;
    velocity_encoder_parameters_t parameters;
    double z1[2];
    double z2[2];
    double theta_previous[2];
    double omega_previous[2];
    double diff_a;
    double diff_b;
    int delay_samples;
    double input_buffer[VELOCITY_ENCODER_BUFFER_LENGTH][2];
    int write_index;
} velocity_encoder_runtime_t;

static velocity_encoder_runtime_t velocity_encoder_runtime;
static uint16_t velocity_encoder_is_initialized;
static uint16_t velocity_encoder_object_initialized;

static double velocity_encoder_round(double value)
{
    if (fabs(value) >= 4.503599627370496E+15) {
        return value;
    }
    if (value >= 0.5) {
        return floor(value + 0.5);
    }
    if (value > -0.5) {
        return 0.0;
    }
    return ceil(value - 0.5);
}

static void velocity_encoder_reset(const velocity_encoder_observation_t *obs,
                                  const velocity_encoder_parameters_t *params)
{
    int i;
    double delay;

    velocity_encoder_runtime.parameters = *params;
    velocity_encoder_runtime.diff_a =
        (2.0 * params->RateTau - params->dT) /
        (2.0 * params->RateTau + params->dT);
    velocity_encoder_runtime.diff_b =
        2.0 / (2.0 * params->RateTau + params->dT);
    velocity_encoder_runtime.theta_previous[0] =
        obs->EncInner * VELOCITY_ENCODER_PI / 180.0;
    velocity_encoder_runtime.theta_previous[1] =
        obs->EncOuter * VELOCITY_ENCODER_PI / 180.0;
    velocity_encoder_runtime.omega_previous[0] = 0.0;
    velocity_encoder_runtime.omega_previous[1] = 0.0;
    velocity_encoder_runtime.z1[0] = 0.0;
    velocity_encoder_runtime.z1[1] = 0.0;
    velocity_encoder_runtime.z2[0] = 0.0;
    velocity_encoder_runtime.z2[1] = 0.0;
    delay = velocity_encoder_round(params->RateDelay / params->dT);
    if (delay < 0.0) {
        delay = 0.0;
    } else if (delay >= VELOCITY_ENCODER_BUFFER_LENGTH) {
        delay = VELOCITY_ENCODER_BUFFER_LENGTH - 1;
    }
    velocity_encoder_runtime.delay_samples = (int)delay;
    memset(velocity_encoder_runtime.input_buffer, 0,
           sizeof(velocity_encoder_runtime.input_buffer));
    velocity_encoder_runtime.write_index = 0;
    velocity_encoder_runtime.output.ActuationOut[0] = 0.0;
    velocity_encoder_runtime.output.ActuationOut[1] = 0.0;
}

void velocity_encoder_generated_initialize(void)
{
    velocity_encoder_object_initialized = 0U;
    velocity_encoder_is_initialized = 1U;
}

void velocity_encoder_generated_terminate(void)
{
    velocity_encoder_is_initialized = 0U;
}

void velocity_encoder_generated_step(
    const velocity_encoder_observation_t *observation,
    const velocity_encoder_parameters_t *parameters,
    uint16_t reset,
    velocity_encoder_output_t *output)
{
    double theta[2];
    double omega[2];
    double reference[2];
    double reference_dot[2];
    double measurement[2];
    double b0[2];
    double old_z2[2];
    double delayed_input[2];
    double predicted[2];
    double bandwidth;
    double z;
    double inner_sine;
    double inner_cosine;
    int delayed_index;
    int i;

    if (!velocity_encoder_is_initialized) {
        velocity_encoder_generated_initialize();
    }
    if (!velocity_encoder_object_initialized) {
        velocity_encoder_reset(observation, parameters);
        velocity_encoder_object_initialized = 1U;
    } else if (reset != 0U) {
        velocity_encoder_reset(observation, parameters);
    } else {
        theta[0] = observation->EncInner * VELOCITY_ENCODER_PI / 180.0;
        theta[1] = observation->EncOuter * VELOCITY_ENCODER_PI / 180.0;
        inner_cosine = cos(theta[0]);
        inner_sine = sin(theta[0]);
        b0[0] = velocity_encoder_runtime.parameters.GyroSignY *
            (velocity_encoder_runtime.parameters.OuterMotorKt *
             velocity_encoder_runtime.parameters.Vdc * inner_cosine /
             (100.0 * velocity_encoder_runtime.parameters.OuterMotorR *
              fmax((velocity_encoder_runtime.parameters.Bk +
                    velocity_encoder_runtime.parameters.Ar *
                        (inner_sine * inner_sine) +
                    velocity_encoder_runtime.parameters.Ad *
                        (inner_cosine * inner_cosine) -
                    velocity_encoder_runtime.parameters.Ard *
                        sin(2.0 * theta[0])),
                   velocity_encoder_runtime.parameters.MinJeq)));
        b0[1] = velocity_encoder_runtime.parameters.GyroSignZ *
            (velocity_encoder_runtime.parameters.InnerMotorKt *
             velocity_encoder_runtime.parameters.Vdc /
             (100.0 * velocity_encoder_runtime.parameters.InnerMotorR *
              velocity_encoder_runtime.parameters.Ae));

        for (i = 0; i < 2; ++i) {
            omega[i] = velocity_encoder_runtime.diff_a *
                           velocity_encoder_runtime.omega_previous[i] +
                       velocity_encoder_runtime.diff_b *
                           (theta[i] -
                            velocity_encoder_runtime.theta_previous[i]);
            velocity_encoder_runtime.theta_previous[i] = theta[i];
            velocity_encoder_runtime.omega_previous[i] = omega[i];
            reference[i] = observation->OmegaRef[i] *
                           VELOCITY_ENCODER_PI / 180.0;
            reference_dot[i] = observation->OmegaDotRef[i] *
                               VELOCITY_ENCODER_PI / 180.0;
        }
        measurement[0] = velocity_encoder_runtime.parameters.GyroSignY *
                         omega[1] * inner_cosine;
        measurement[1] = velocity_encoder_runtime.parameters.GyroSignZ *
                         omega[0];
        delayed_index = velocity_encoder_runtime.write_index - 1 -
                        velocity_encoder_runtime.delay_samples;
        while (delayed_index < 0) {
            delayed_index += VELOCITY_ENCODER_BUFFER_LENGTH;
        }
        delayed_index %= VELOCITY_ENCODER_BUFFER_LENGTH;
        bandwidth = 4.0 / velocity_encoder_runtime.parameters.RateTsettle;
        z = exp(-(velocity_encoder_runtime.parameters.RateKob * bandwidth) *
                velocity_encoder_runtime.parameters.dT);
        for (i = 0; i < 2; ++i) {
            old_z2[i] = velocity_encoder_runtime.z2[i];
            delayed_input[i] =
                velocity_encoder_runtime.input_buffer[delayed_index][i];
            predicted[i] = velocity_encoder_runtime.z1[i] +
                velocity_encoder_runtime.parameters.dT *
                    (old_z2[i] + delayed_input[i]);
            velocity_encoder_runtime.z1[i] = predicted[i] +
                (1.0 - z * z) * (measurement[i] - predicted[i]);
            velocity_encoder_runtime.z2[i] = old_z2[i] +
                ((1.0 - z) * (1.0 - z) /
                 velocity_encoder_runtime.parameters.dT) *
                    (measurement[i] - predicted[i]);
            omega[i] = (bandwidth *
                            (reference[i] - velocity_encoder_runtime.z1[i]) +
                        reference_dot[i] - velocity_encoder_runtime.z2[i]) /
                       b0[i];
            omega[i] = fmin(fmax(omega[i],
                                -velocity_encoder_runtime.parameters.MaxActuationOut),
                            velocity_encoder_runtime.parameters.MaxActuationOut);
            velocity_encoder_runtime.input_buffer[
                velocity_encoder_runtime.write_index][i] = b0[i] * omega[i];
        }
        velocity_encoder_runtime.write_index++;
        if (velocity_encoder_runtime.write_index >=
            VELOCITY_ENCODER_BUFFER_LENGTH) {
            velocity_encoder_runtime.write_index = 0;
        }
        velocity_encoder_runtime.output.ActuationOut[0] = omega[1];
        velocity_encoder_runtime.output.ActuationOut[1] = omega[0];
    }
    *output = velocity_encoder_runtime.output;
}
