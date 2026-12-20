#include <stdint.h>
#ifndef SCI_INTERFACE_H
#define SCI_INTERFACE_H

#include "clock_config.h"
#include "board_pins.h"
#include "DSP2833x_Device.h"

/*
 * F28335 SCI-A/B/C, 8N1, FIFO. Pin mux is in gpio_interface.
 * Each port has a static TX/RX ring. RX ISR pushes RX; TX FIFO interrupts
 * drain queued bytes asynchronously.
 *
 * Schematic (drive.md):
 *   SCI_A  GPIO35/36  SCITXDA/SCIRXDA  mux 1  DSP_UART_1
 *   SCI_B  GPIO14/15  SCITXDB/SCIRXDB  mux 2  DSP_UART_2
 *   SCI_C  GPIO63/62  SCITXDC/SCIRXDC  mux 1  DSP_UART_3
 *
 * LSPCLK = SYSCLKOUT / 4  (InitSysCtrl LOSPCP = 2)
 * baud = LSPCLK / ((BRR + 1) * 8)
 */

typedef enum
{
    SCI_A = 0,
    SCI_B = 1,
    SCI_C = 2
} sci_module_t;

#define SCI_COUNT                   3U

#define SCI_A_PIN_TX                PIN_DSP_TX1
#define SCI_A_PIN_RX                PIN_DSP_RX1
#define SCI_A_PIN_MUX               1U

#define SCI_B_PIN_TX                PIN_DSP_TX2
#define SCI_B_PIN_RX                PIN_DSP_RX2
#define SCI_B_PIN_MUX               2U

#define SCI_C_PIN_TX                PIN_DSP_TX3
#define SCI_C_PIN_RX                PIN_DSP_RX3
#define SCI_C_PIN_MUX               1U

/* Configure each SCI port's baud rate independently. */
#define SCI_LSPCLK_HZ               ((SYSCLK_MHZ * 1000000UL) / 4UL)
#define SCI_A_BAUD_HZ               115200UL
#define SCI_B_BAUD_HZ               115200UL
#define SCI_C_BAUD_HZ               115200UL

#define SCI_A_BAUD_DIV              ((SCI_LSPCLK_HZ + (SCI_A_BAUD_HZ * 4UL)) / (SCI_A_BAUD_HZ * 8UL))
#define SCI_B_BAUD_DIV              ((SCI_LSPCLK_HZ + (SCI_B_BAUD_HZ * 4UL)) / (SCI_B_BAUD_HZ * 8UL))
#define SCI_C_BAUD_DIV              ((SCI_LSPCLK_HZ + (SCI_C_BAUD_HZ * 4UL)) / (SCI_C_BAUD_HZ * 8UL))
#define SCI_A_BRR                   (SCI_A_BAUD_DIV - 1UL)
#define SCI_B_BRR                   (SCI_B_BAUD_DIV - 1UL)
#define SCI_C_BRR                   (SCI_C_BAUD_DIV - 1UL)

#if (SCI_A_BAUD_HZ == 0UL) || (SCI_B_BAUD_HZ == 0UL) || (SCI_C_BAUD_HZ == 0UL)
#error "SCI baud rates must be > 0."
#endif
#if (SCI_A_BAUD_DIV < 1UL) || (SCI_B_BAUD_DIV < 1UL) || (SCI_C_BAUD_DIV < 1UL)
#error "SCI baud rate too high for LSPCLK."
#endif
#if (SCI_A_BAUD_DIV > 65536UL) || (SCI_B_BAUD_DIV > 65536UL) || (SCI_C_BAUD_DIV > 65536UL)
#error "SCI baud rate too low for 16-bit BRR."
#endif

typedef enum
{
    SCI_TX = 0,
    SCI_RX = 1
} sci_dir_t;

typedef struct
{
    uint16_t data;
} sci_msg_t;

#define SCI_QUEUE_LEN               150U
#define SCI_TX_QUEUE_CAPACITY       (SCI_QUEUE_LEN - 1U)

void sci_init(void);
/* Queue bytes for asynchronous TX; returns 1 if accepted, otherwise 0. */
uint16_t sci_tx(sci_module_t mod, const sci_msg_t *msg);
/* Queue a complete byte frame atomically; no bytes are queued if it will not fit. */
uint16_t sci_tx_bytes(sci_module_t mod, const uint16_t *data, uint16_t n);
uint16_t sci_rx(sci_module_t mod, sci_msg_t *msg);
uint16_t sci_tx_queue_level(sci_module_t mod);
uint16_t sci_tx_queue_high_water(sci_module_t mod);
uint32_t sci_tx_queue_rejections(sci_module_t mod);
/* RX error recovery resets the TX FIFO; this counts those recovery events. */
uint32_t sci_tx_recovery_count(sci_module_t mod);

#endif /* SCI_INTERFACE_H */
