#include <stdint.h>
#ifndef SCI_TEST_H
#define SCI_TEST_H

#include "../../driver_interface/sci/sci_interface.h"

/*
 * Every 200 ms queue one incrementing uint8_t on SCI_A and SCI_C TX.
 * Pop RX queues into sci_*_test_data and echo via TX queue.
 * Accepted TX data drains through SCI FIFO interrupts.
 * sci_a_test_data / sci_b_test_data / sci_c_test_data:
 *   [0]=last queued TX, [1]=last RX, [2]=accepted TX count, [3]=RX count.
 */
extern volatile uint16_t sci_a_test_data[4];
extern volatile uint16_t sci_b_test_data[4];
extern volatile uint16_t sci_c_test_data[4];
extern volatile uint16_t sci_test_tx_drop_count[SCI_COUNT];

void sci_test_initialize(void);
void sci_test(void);

#endif /* SCI_TEST_H */
