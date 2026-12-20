#ifndef VELOCITY_ENCODER_GENERATED_H
#define VELOCITY_ENCODER_GENERATED_H

#include <stdint.h>

typedef struct
{
    double EncInner;
    double EncOuter;
    double GyroVec[3];
    double AccelVec[3];
    double OmegaRef[2];
    double OmegaDotRef[2];
} velocity_encoder_observation_t;

typedef struct
{
    double AverageEncInner;
    double AverageEncOuter;
    double AverageGyroVec[3];
    double AverageAccVec[3];
    double MaxAngleInnerGimbal;
    double MaxAngleOuterGimbal;
    double MaxActuationOut;
    double dT;
    double InnerMotorKt;
    double InnerMotorR;
    double OuterMotorKt;
    double OuterMotorR;
    double Vdc;
    double Ae;
    double Ar;
    double Ad;
    double Ard;
    double Bk;
    double RateKob;
    double RateTsettle;
    double RateTau;
    double RateDelay;
    double GyroSignY;
    double GyroSignZ;
    double PositionKob;
    double PositionTsettle;
    double MinJeq;
    double MinAbsCosEpsilon;
} velocity_encoder_parameters_t;

typedef struct
{
    double ActuationOut[2];
} velocity_encoder_output_t;

void velocity_encoder_generated_initialize(void);
void velocity_encoder_generated_terminate(void);
void velocity_encoder_generated_step(
    const velocity_encoder_observation_t *observation,
    const velocity_encoder_parameters_t *parameters,
    uint16_t reset,
    velocity_encoder_output_t *output);

#endif
