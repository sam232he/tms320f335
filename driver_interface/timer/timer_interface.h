#include <stdint.h>
#ifndef TIMER_INTERFACE_H
#define TIMER_INTERFACE_H

#include "../init/clock_config.h"
#include "../../hardware/headers/include/DSP2833x_Device.h"

/*
 * F28335 CPU Timer 0. Counts SYSCLKOUT, no prescale. PIE INT1.7.
 * ISR increments timer_tick() once per period.
 *
 * PRD = SYSCLK_MHZ * TIMER_PERIOD_US
 * 125 MHz, 1000 us -> 125,000 clocks = 1 ms.
 *
 * CPU Timer 1 is a free-running 1 MHz counter for execution-time measurement.
 */

#define TIMER_PERIOD_US             1000UL      /* 1 ms */
#define TIMER_EXECUTION_TICK_HZ     1000000UL   /* 1 us per count */

#define TIMER_PRD                   (SYSCLK_MHZ * TIMER_PERIOD_US)
#define TIMER_EXECUTION_PRESCALE    ((SYSCLK_MHZ * 1000000UL) / TIMER_EXECUTION_TICK_HZ)
#define TIMER_EXECUTION_TDDR        (TIMER_EXECUTION_PRESCALE - 1UL)

#if (TIMER_PERIOD_US == 0UL)
#error "TIMER_PERIOD_US must be > 0."
#endif
#if (TIMER_PERIOD_US > (0xFFFFFFFFUL / SYSCLK_MHZ))
#error "TIMER_PERIOD_US too long for 32-bit PRD at this SYSCLK."
#endif
#if (((SYSCLK_MHZ * 1000000UL) % TIMER_EXECUTION_TICK_HZ) != 0UL)
#error "CPU Timer 1 clock must divide evenly to produce 1 us ticks."
#endif
#if (TIMER_EXECUTION_PRESCALE < 1UL) || (TIMER_EXECUTION_PRESCALE > 65536UL)
#error "CPU Timer 1 prescale is outside its 16-bit range."
#endif

void timer_init(void);
uint32_t timer_tick(void);            /* 1 ms count */
uint32_t timer_us_now(void);          /* wrapping 1 us counter */
uint32_t timer_elapsed_us(uint32_t start_us); /* valid for intervals < 2^32 us */

#endif /* TIMER_INTERFACE_H */
