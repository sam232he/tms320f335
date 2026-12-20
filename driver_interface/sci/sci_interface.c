#include <stdint.h>
#include "sci_interface.h"
#include "DSP28x_Project.h"

#define SCI_TX_FIFO_DEPTH            16U
#define SCI_TX_FIFO_LEVEL            8U

static sci_msg_t sci_rx_q_buf[SCI_COUNT][SCI_QUEUE_LEN];
static volatile uint16_t sci_rx_q_head[SCI_COUNT];
static volatile uint16_t sci_rx_q_tail[SCI_COUNT];
static volatile uint16_t sci_rx_q_n[SCI_COUNT];
static volatile sci_msg_t sci_tx_q_buf[SCI_COUNT][SCI_QUEUE_LEN];
static volatile uint16_t sci_tx_q_head[SCI_COUNT];
static volatile uint16_t sci_tx_q_tail[SCI_COUNT];
static volatile uint16_t sci_tx_q_high_water[SCI_COUNT];
static volatile uint32_t sci_tx_q_rejections[SCI_COUNT];
static volatile uint32_t sci_tx_recovery_events[SCI_COUNT];

static uint16_t sci_mod_ok(sci_module_t mod)
{
    return (((uint16_t)mod < SCI_COUNT) ? 1U : 0U);
}

static uint16_t sci_rx_q_push(sci_module_t mod, const sci_msg_t *msg)
{
    uint16_t m;

    if ((msg == 0) || (sci_mod_ok(mod) == 0U))
    {
        return (0U);
    }

    m = (uint16_t)mod;
    if (sci_rx_q_n[m] >= SCI_QUEUE_LEN)
    {
        return (0U);
    }

    sci_rx_q_buf[m][sci_rx_q_head[m]] = *msg;
    sci_rx_q_head[m]++;
    if (sci_rx_q_head[m] >= SCI_QUEUE_LEN)
    {
        sci_rx_q_head[m] = 0U;
    }
    sci_rx_q_n[m]++;
    return (1U);
}

static uint16_t sci_rx_q_pop(sci_module_t mod, sci_msg_t *msg)
{
    uint16_t m;
    uint16_t ok;

    if ((msg == 0) || (sci_mod_ok(mod) == 0U))
    {
        return (0U);
    }

    m = (uint16_t)mod;
    DINT;

    if (sci_rx_q_n[m] == 0U)
    {
        ok = 0U;
    }
    else
    {
        *msg = sci_rx_q_buf[m][sci_rx_q_tail[m]];
        sci_rx_q_tail[m]++;
        if (sci_rx_q_tail[m] >= SCI_QUEUE_LEN)
        {
            sci_rx_q_tail[m] = 0U;
        }
        sci_rx_q_n[m]--;
        ok = 1U;
    }

    EINT;
    return (ok);
}

static uint16_t sci_tx_queue_used(uint16_t m)
{
    uint16_t head;
    uint16_t tail;

    head = sci_tx_q_head[m];
    tail = sci_tx_q_tail[m];
    if (head >= tail)
    {
        return ((uint16_t)(head - tail));
    }
    return ((uint16_t)(SCI_QUEUE_LEN - tail + head));
}

static uint16_t sci_tx_next_index(uint16_t index)
{
    index++;
    return ((index >= SCI_QUEUE_LEN) ? 0U : index);
}

static void sci_tx_request_service(sci_module_t mod)
{
    switch (mod)
    {
        case SCI_A:
            PieCtrlRegs.PIEIFR9.bit.INTx2 = 1U;
            break;
        case SCI_B:
            PieCtrlRegs.PIEIFR9.bit.INTx4 = 1U;
            break;
        case SCI_C:
            PieCtrlRegs.PIEIFR8.bit.INTx6 = 1U;
            break;
        default:
            break;
    }
}

static uint16_t sci_tx_enqueue(sci_module_t mod, const uint16_t *data,
                               uint16_t n)
{
    uint16_t m;
    uint16_t head;
    uint16_t used;
    uint16_t free_slots;
    uint16_t i;

    if ((data == 0) || (n == 0U) || (sci_mod_ok(mod) == 0U))
    {
        return (0U);
    }

    m = (uint16_t)mod;
    head = sci_tx_q_head[m];
    used = sci_tx_queue_used(m);
    free_slots = (uint16_t)((SCI_QUEUE_LEN - 1U) - used);
    if (n > free_slots)
    {
        sci_tx_q_rejections[m]++;
        return (0U);
    }

    for (i = 0U; i < n; i++)
    {
        sci_tx_q_buf[m][head].data = data[i];
        head = sci_tx_next_index(head);
    }

    if ((uint16_t)(used + n) > sci_tx_q_high_water[m])
    {
        sci_tx_q_high_water[m] = (uint16_t)(used + n);
    }

    /* Publish only after every byte of the atomic enqueue is in the ring. */
    sci_tx_q_head[m] = head;
    sci_tx_request_service(mod);
    return (1U);
}

uint16_t sci_tx(sci_module_t mod, const sci_msg_t *msg)
{
    return ((msg == 0) ? 0U : sci_tx_enqueue(mod, &msg->data, 1U));
}

uint16_t sci_tx_bytes(sci_module_t mod, const uint16_t *data, uint16_t n)
{
    return (sci_tx_enqueue(mod, data, n));
}

uint16_t sci_tx_queue_level(sci_module_t mod)
{
    if (sci_mod_ok(mod) == 0U)
    {
        return (0U);
    }
    return (sci_tx_queue_used((uint16_t)mod));
}

uint16_t sci_tx_queue_high_water(sci_module_t mod)
{
    if (sci_mod_ok(mod) == 0U)
    {
        return (0U);
    }
    return (sci_tx_q_high_water[(uint16_t)mod]);
}

uint32_t sci_tx_queue_rejections(sci_module_t mod)
{
    if (sci_mod_ok(mod) == 0U)
    {
        return (0UL);
    }
    return (sci_tx_q_rejections[(uint16_t)mod]);
}

uint32_t sci_tx_recovery_count(sci_module_t mod)
{
    if (sci_mod_ok(mod) == 0U)
    {
        return (0UL);
    }
    return (sci_tx_recovery_events[(uint16_t)mod]);
}

uint16_t sci_rx(sci_module_t mod, sci_msg_t *msg)
{
    return (sci_rx_q_pop(mod, msg));
}

static volatile struct SCI_REGS *sci_regs(sci_module_t mod)
{
    switch (mod)
    {
        case SCI_B: return (&ScibRegs);
        case SCI_C: return (&ScicRegs);
        default:    return (&SciaRegs);
    }
}

static void sci_irq_gates_enable(volatile struct SCI_REGS *regs)
{
    /*
     * FIFO flags do not reach the PIE unless these are set.
     * scia_fifo_init() in the F2833x interrupt example sets both,
     * and leaves TXFFIENA/RXFFIENA as the per-FIFO enables.
     */
    regs->SCICTL2.bit.TXINTENA = 1;
    regs->SCICTL2.bit.RXBKINTENA = 1;
}

static void sci_port_init(volatile struct SCI_REGS *regs, uint16_t brr)
{
    regs->SCICCR.all = 0x0007U;       /* 8 data, 1 stop, no parity, idle */
    regs->SCICTL1.all = 0x0003U;      /* RXENA + TXENA, hold SWRESET */
    sci_irq_gates_enable(regs);
    regs->SCIHBAUD = (uint16_t)((brr >> 8) & 0xFFU);
    regs->SCILBAUD = (uint16_t)(brr & 0xFFU);

    /* Hold both FIFOs in reset until SWRESET is released. */
    regs->SCIFFTX.all = 0xC040U;      /* SCIRST, SCIFFENA, TXFFINTCLR */
    regs->SCIFFTX.bit.TXFFIL = SCI_TX_FIFO_LEVEL;
    regs->SCIFFTX.bit.TXFFIENA = 0U;  /* idle TXFFST <= TXFFIL would spin */
    regs->SCIFFRX.all = 0x0061U;      /* RXFFIL=1, RXFFIENA, RXFFINTCLR */
    regs->SCIFFCT.all = 0x0000U;
    regs->SCIPRI.bit.FREE = 1;
    regs->SCIPRI.bit.SOFT = 0;

    regs->SCICTL1.all = 0x0063U;      /* SWRESET + RXERRINTENA */
    regs->SCIFFTX.bit.TXFIFOXRESET = 1;
    regs->SCIFFRX.bit.RXFIFORESET = 1;
}

/* SPRUFZ5: BRKDT (and latched RXERROR) clear only via SWRESET. FIFO
 * pointers are not restored; pulse TX/RX FIFO reset after. */
static void sci_rx_recover(sci_module_t mod,
                           volatile struct SCI_REGS *regs)
{
    uint16_t m;

    m = (uint16_t)mod;
    regs->SCIFFTX.bit.TXFFIENA = 0U;
    regs->SCICTL1.all = 0x0003U;      /* SWRESET=0, RX/TX still selected */
    regs->SCIFFTX.bit.TXFIFOXRESET = 0;
    regs->SCIFFRX.bit.RXFIFORESET = 0;
    regs->SCICTL1.all = 0x0063U;      /* SWRESET + RXERRINTENA */
    sci_irq_gates_enable(regs);
    regs->SCIFFTX.bit.TXFFIL = SCI_TX_FIFO_LEVEL;
    regs->SCIFFTX.bit.TXFFIENA = 0U;
    regs->SCIFFTX.bit.TXFFINTCLR = 1U;
    regs->SCIFFTX.bit.TXFIFOXRESET = 1;
    regs->SCIFFRX.bit.RXFFOVRCLR = 1;
    regs->SCIFFRX.bit.RXFFINTCLR = 1;
    regs->SCIFFRX.bit.RXFIFORESET = 1;
    sci_tx_recovery_events[m]++;
    if (sci_tx_q_head[m] != sci_tx_q_tail[m])
    {
        sci_tx_request_service(mod);
    }
}

/*
 * Drain the hardware RX FIFO into the software RX queue.
 * Always empty the FIFO even if the queue is full.
 * Framing/parity FIFO bytes are dropped. BRKDT/RXERROR need SWRESET
 * or this port stops receiving until a device reset (SPRUFZ5).
 */
static void sci_rx_to_queue(sci_module_t mod)
{
    volatile struct SCI_REGS *regs;
    sci_msg_t msg;
    uint16_t raw;

    regs = sci_regs(mod);
    while (regs->SCIFFRX.bit.RXFFST != 0U)
    {
        raw = regs->SCIRXBUF.all;
        if ((raw & 0xC000U) != 0U)    /* SCIFFFE | SCIFFPE */
        {
            continue;
        }
        msg.data = raw & 0xFFU;
        (void)sci_rx_q_push(mod, &msg);
    }
    if (regs->SCIRXST.bit.RXERROR != 0U)
    {
        sci_rx_recover(mod, regs);
    }
    else
    {
        regs->SCIFFRX.bit.RXFFOVRCLR = 1;
        regs->SCIFFRX.bit.RXFFINTCLR = 1;
    }
}

interrupt void sci_rx_isr_a(void)
{
    sci_rx_to_queue(SCI_A);
    PieCtrlRegs.PIEACK.all = PIEACK_GROUP9;
}

interrupt void sci_rx_isr_b(void)
{
    sci_rx_to_queue(SCI_B);
    PieCtrlRegs.PIEACK.all = PIEACK_GROUP9;
}

interrupt void sci_rx_isr_c(void)
{
    sci_rx_to_queue(SCI_C);
    PieCtrlRegs.PIEACK.all = PIEACK_GROUP8;
}

static void sci_tx_service(sci_module_t mod)
{
    volatile struct SCI_REGS *regs;
    uint16_t m;
    uint16_t fifo_count;
    uint16_t free_slots;
    uint16_t i;
    uint16_t head;
    uint16_t tail;

    m = (uint16_t)mod;
    regs = sci_regs(mod);

    regs->SCIFFTX.bit.TXFFINTCLR = 1U;
    fifo_count = regs->SCIFFTX.bit.TXFFST;
    free_slots = (fifo_count < SCI_TX_FIFO_DEPTH)
                     ? (uint16_t)(SCI_TX_FIFO_DEPTH - fifo_count)
                     : 0U;

    for (i = 0U; i < free_slots; i++)
    {
        head = sci_tx_q_head[m];
        tail = sci_tx_q_tail[m];
        if (head == tail)
        {
            break;
        }

        regs->SCITXBUF =
            (uint16_t)(sci_tx_q_buf[m][tail].data & 0x00FFU);
        sci_tx_q_tail[m] = sci_tx_next_index(tail);
    }

    head = sci_tx_q_head[m];
    tail = sci_tx_q_tail[m];
    if (head != tail)
    {
        regs->SCIFFTX.bit.TXFFIENA = 1U;
    }
    else
    {
        regs->SCIFFTX.bit.TXFFIENA = 0U;
        if (sci_tx_q_head[m] != sci_tx_q_tail[m])
        {
            regs->SCIFFTX.bit.TXFFIENA = 1U;
            sci_tx_request_service(mod);
        }
    }
}

interrupt void sci_tx_isr_a(void)
{
    sci_tx_service(SCI_A);
    PieCtrlRegs.PIEACK.all = PIEACK_GROUP9;
}

interrupt void sci_tx_isr_b(void)
{
    sci_tx_service(SCI_B);
    PieCtrlRegs.PIEACK.all = PIEACK_GROUP9;
}

interrupt void sci_tx_isr_c(void)
{
    sci_tx_service(SCI_C);
    PieCtrlRegs.PIEACK.all = PIEACK_GROUP8;
}

static void sci_rx_int_enable(void)
{
    EALLOW;
    PieVectTable.SCIRXINTA = &sci_rx_isr_a;
    PieVectTable.SCIRXINTB = &sci_rx_isr_b;
    PieVectTable.SCIRXINTC = &sci_rx_isr_c;
    EDIS;

    PieCtrlRegs.PIEIER9.bit.INTx1 = 1;   /* SCIRXINTA */
    PieCtrlRegs.PIEIER9.bit.INTx3 = 1;   /* SCIRXINTB */
    PieCtrlRegs.PIEIER8.bit.INTx5 = 1;   /* SCIRXINTC */
    PieCtrlRegs.PIEACK.all = PIEACK_GROUP8 | PIEACK_GROUP9;
    IER |= (M_INT8 | M_INT9);
}

static void sci_tx_int_enable(void)
{
    EALLOW;
    PieVectTable.SCITXINTA = &sci_tx_isr_a;
    PieVectTable.SCITXINTB = &sci_tx_isr_b;
    PieVectTable.SCITXINTC = &sci_tx_isr_c;
    EDIS;

    PieCtrlRegs.PIEIER9.bit.INTx2 = 1U;
    PieCtrlRegs.PIEIER9.bit.INTx4 = 1U;
    PieCtrlRegs.PIEIER8.bit.INTx6 = 1U;
    PieCtrlRegs.PIEACK.all = PIEACK_GROUP8 | PIEACK_GROUP9;
    IER |= (M_INT8 | M_INT9);
}

void sci_init(void)
{
    uint16_t i;

    sci_port_init(&SciaRegs, (uint16_t)SCI_A_BRR);
    sci_port_init(&ScibRegs, (uint16_t)SCI_B_BRR);
    sci_port_init(&ScicRegs, (uint16_t)SCI_C_BRR);

    /* COFF ABI does not zero .ebss. Reset queues so head/tail/n are valid. */
    for (i = 0U; i < SCI_COUNT; i++)
    {
        sci_rx_q_head[i] = 0U;
        sci_rx_q_tail[i] = 0U;
        sci_rx_q_n[i] = 0U;
        sci_tx_q_head[i] = 0U;
        sci_tx_q_tail[i] = 0U;
        sci_tx_q_high_water[i] = 0U;
        sci_tx_q_rejections[i] = 0UL;
        sci_tx_recovery_events[i] = 0UL;
    }

    sci_rx_int_enable();
    sci_tx_int_enable();
}
