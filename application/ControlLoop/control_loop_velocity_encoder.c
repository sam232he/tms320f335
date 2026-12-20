#include <stdint.h>
#include "control_loop.h"
#include "../telemetry/telemetry.h"
#include "velocity_encoder/velocity_encoder_generated.h"

static void velocity_encoder_observation(
    const control_loop_observation_t *in,
    velocity_encoder_observation_t *out)
{
    uint16_t i;
    out->EncInner = in->enc_inner_deg;
    out->EncOuter = in->enc_outer_deg;
    for (i = 0U; i < 3U; ++i) {
        out->GyroVec[i] = in->gyro_deg_s[i];
        out->AccelVec[i] = in->accel[i];
    }
    for (i = 0U; i < 2U; ++i) {
        out->OmegaRef[i] = in->velocity_ref_deg_s[i];
        out->OmegaDotRef[i] = in->velocity_ref_accel_deg_s2[i];
    }
}

static void velocity_encoder_parameters(
    const control_loop_parameters_t *in,
    velocity_encoder_parameters_t *out)
{
    uint16_t i;
    out->AverageEncInner = in->average_enc_inner_deg;
    out->AverageEncOuter = in->average_enc_outer_deg;
    for (i = 0U; i < 3U; ++i) {
        out->AverageGyroVec[i] = in->average_gyro_deg_s[i];
        out->AverageAccVec[i] = in->average_accel[i];
    }
    out->MaxAngleInnerGimbal = in->max_angle_inner_deg;
    out->MaxAngleOuterGimbal = in->max_angle_outer_deg;
    out->MaxActuationOut = in->max_actuation;
    out->dT = in->dt_s;
    out->InnerMotorKt = in->inner_motor_kt;
    out->InnerMotorR = in->inner_motor_resistance;
    out->OuterMotorKt = in->outer_motor_kt;
    out->OuterMotorR = in->outer_motor_resistance;
    out->Vdc = in->bus_voltage;
    out->Ae = in->ae;
    out->Ar = in->ar;
    out->Ad = in->ad;
    out->Ard = in->ard;
    out->Bk = in->bk;
    out->RateKob = in->rate_kob;
    out->RateTsettle = in->rate_tsettle_s;
    out->RateTau = in->velocity_encoder_rate_tau_s;
    out->RateDelay = in->velocity_encoder_rate_delay_s;
    out->GyroSignY = in->velocity_encoder_gyro_sign_y;
    out->GyroSignZ = in->velocity_encoder_gyro_sign_z;
    out->PositionKob = in->position_kob;
    out->PositionTsettle = in->position_tsettle_s;
    out->MinJeq = in->min_jeq;
    out->MinAbsCosEpsilon = in->min_abs_cos_epsilon;
}

void control_loop_velocity_encoder_step(
    const control_loop_observation_t *observation,
    const control_loop_parameters_t *parameters,
    uint16_t reset,
    double actuator[2])
{
    velocity_encoder_observation_t generated_observation;
    velocity_encoder_parameters_t generated_parameters;
    velocity_encoder_output_t generated_output;

    velocity_encoder_observation(observation, &generated_observation);
    velocity_encoder_parameters(parameters, &generated_parameters);
    velocity_encoder_generated_step(&generated_observation,
                                    &generated_parameters, reset,
                                    &generated_output);
    actuator[0] = generated_output.ActuationOut[0];
    actuator[1] = generated_output.ActuationOut[1];
    telemetry_capture_actuation_command(actuator);
    telemetry_capture_velocity_references(generated_observation.OmegaRef,
                                          generated_observation.OmegaDotRef);
    telemetry_capture_reset_flag((reset != 0U) ? 1U : 0U);
}
