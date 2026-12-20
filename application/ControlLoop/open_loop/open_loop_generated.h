#ifndef OPEN_LOOP_GENERATED_H
#define OPEN_LOOP_GENERATED_H

#include <stdint.h>

typedef struct
{
    double EncInner;
    double EncOuter;
    double GyroVec[3];
    double AccelVec[3];
} open_loop_observation_t;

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
    double PositionKob;
    double PositionTsettle;
    double MinJeq;
    double MinAbsCosEpsilon;
} open_loop_parameters_t;

typedef struct
{
    double ActuationOut[2];
} open_loop_output_t;

void open_loop_generated_initialize(void);
void open_loop_generated_terminate(void);
void open_loop_generated_step(const open_loop_observation_t *observation,
                              const open_loop_parameters_t *parameters,
                              uint16_t reset,
                              open_loop_output_t *output);

#endif
