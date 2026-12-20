#include <stdint.h>
#include "timer_interface.h"
#include "DSP28x_Project.h"

/* COFF ABI does not zero .ebss. Explicit init puts this in .cinit. */
static volatile uint32_t timer_ticks = 0UL;

interrupt void timer0_isr(void)
{
    CpuTimer0Regs.TCR.bit.TIF = 1;
    timer_ticks++;
    PieCtrlRegs.PIEACK.all = PIEACK_GROUP1;
}

static void timer1_execution_init(void)
{
    StopCpuTimer1();
    CpuTimer1Regs.PRD.all = 0xFFFFFFFFUL;
    CpuTimer1Regs.TPR.all = (uint16_t)(TIMER_EXECUTION_TDDR & 0x00FFUL);
    CpuTimer1Regs.TPRH.all = (uint16_t)((TIMER_EXECUTION_TDDR >> 8) & 0x00FFUL);
    CpuTimer1Regs.TCR.bit.TRB = 1;
    CpuTimer1Regs.TCR.bit.SOFT = 0;
    CpuTimer1Regs.TCR.bit.FREE = 1;
    CpuTimer1Regs.TCR.bit.TIE = 0;
    StartCpuTimer1();
}

static uint32_t timer1_counter_read(void)
{
    uint16_t high_before;
    uint16_t low;
    uint16_t high_after;

    do
    {
        high_before = CpuTimer1Regs.TIM.half.MSW;
        low = CpuTimer1Regs.TIM.half.LSW;
        high_after = CpuTimer1Regs.TIM.half.MSW;
    } while (high_before != high_after);

    return (((uint32_t)high_after << 16) | (uint32_t)low);
}

void timer_init(void)
{
    StopCpuTimer0();
    CpuTimer0Regs.PRD.all = TIMER_PRD;
    CpuTimer0Regs.TPR.all = 0;
    CpuTimer0Regs.TPRH.all = 0;
    CpuTimer0Regs.TCR.bit.TRB = 1;
    CpuTimer0Regs.TCR.bit.SOFT = 0;
    CpuTimer0Regs.TCR.bit.FREE = 1;
    CpuTimer0Regs.TCR.bit.TIE = 1;

    EALLOW;
    PieVectTable.TINT0 = &timer0_isr;
    EDIS;

    PieCtrlRegs.PIEIER1.bit.INTx7 = 1;
    PieCtrlRegs.PIEACK.all = PIEACK_GROUP1;
    IER |= M_INT1;

    StartCpuTimer0();
    timer1_execution_init();
}

uint32_t timer_tick(void)
{
    return (timer_ticks);
}

uint32_t timer_us_now(void)
{
    return (0xFFFFFFFFUL - timer1_counter_read());
}

uint32_t timer_elapsed_us(uint32_t start_us)
{
    return (timer_us_now() - start_us);
}
