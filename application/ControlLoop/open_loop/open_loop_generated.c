#include "open_loop_generated.h"
#include "../position/rt_nonfinite.h"
#include <math.h>

static uint16_t open_loop_is_initialized;
static uint16_t open_loop_state_initialized;
static double open_loop_k;
static double open_loop_u;
static uint16_t open_loop_lfsr;
static uint16_t open_loop_fault;
static uint16_t open_loop_finished;

static double open_loop_round(double value)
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

void open_loop_generated_initialize(void)
{
    open_loop_state_initialized = 0U;
    open_loop_is_initialized = 1U;
}

void open_loop_generated_terminate(void)
{
    open_loop_is_initialized = 0U;
}

void open_loop_generated_step(const open_loop_observation_t *observation,
                              const open_loop_parameters_t *parameters,
                              uint16_t reset,
                              open_loop_output_t *output)
{
    double nstart;
    double finish_count;
    double period;
    uint16_t feedback;

    output->ActuationOut[0] = 0.0;
    output->ActuationOut[1] = 0.0;
    if (!open_loop_is_initialized) {
        open_loop_generated_initialize();
    }
    if ((!open_loop_state_initialized) || (reset != 0U)) {
        open_loop_k = 0.0;
        open_loop_state_initialized = 1U;
        open_loop_lfsr = 12345U;
        open_loop_u = 0.0;
        open_loop_finished = 0U;
        open_loop_fault = 0U;
        return;
    }

    nstart = open_loop_round(1.0 / parameters->dT);
    finish_count = open_loop_round(7.0 / parameters->dT);
    if (rtIsInf(observation->EncInner) || rtIsNaN(observation->EncInner) ||
        rtIsInf(observation->EncOuter) || rtIsNaN(observation->EncOuter) ||
        (fabs(observation->EncInner) >= parameters->MaxAngleInnerGimbal) ||
        (fabs(observation->EncOuter) >= parameters->MaxAngleOuterGimbal)) {
        open_loop_fault = 1U;
    }
    open_loop_finished =
        ((open_loop_k >= (nstart + finish_count)) || open_loop_finished);
    if ((!open_loop_finished) && (!open_loop_fault)) {
        if (open_loop_k >= nstart) {
            period = fmax(1.0, open_loop_round(0.1 / parameters->dT));
            if (fmod(open_loop_k - nstart, period) == 0.0) {
                feedback = (uint16_t)(((open_loop_lfsr & 1U) != 0U) ^
                                      ((open_loop_lfsr & 4U) != 0U) ^
                                      ((open_loop_lfsr & 8U) != 0U) ^
                                      ((open_loop_lfsr & 32U) != 0U));
                open_loop_lfsr =
                    (uint16_t)((open_loop_lfsr >> 1) |
                               (feedback << 15));
                open_loop_u = ((open_loop_lfsr & 1U) != 0U) ? 1.0 : -1.0;
            }
        } else {
            open_loop_u = 0.0;
        }
        open_loop_u = fmin(fmax(open_loop_u, -parameters->MaxActuationOut),
                           parameters->MaxActuationOut);
        output->ActuationOut[0] = open_loop_u;
        open_loop_k++;
    }
}
