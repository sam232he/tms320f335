#include <stdint.h>
#include "adc_interface.h"
#include "DSP28x_Project.h"

static const adc_ch_t adc_slot_ch[] = { ADC_SLOT_LIST };
#define ADC_SLOT_COUNT  ((uint16_t)(sizeof(adc_slot_ch) / sizeof(adc_slot_ch[0])))
#define ADC_SLOT_MAX    16U     /* cascaded SEQ: A0-A7 + B0-B7 */

static volatile uint16_t adc_result[sizeof(adc_slot_ch) / sizeof(adc_slot_ch[0])];

static uint16_t adc_n_slots(void)
{
    uint16_t n;

    n = ADC_SLOT_COUNT;
    if (n < 1U)
    {
        n = 1U;
    }
    else if (n > ADC_SLOT_MAX)
    {
        n = ADC_SLOT_MAX;
    }
    return (n);
}

static void adc_write_conv(uint16_t index, uint16_t ch)
{
    uint16_t shift;
    uint16_t mask;
    uint16_t field;

    shift = (uint16_t)((index & 3U) * 4U);
    mask = (uint16_t)(0x000FU << shift);
    field = (uint16_t)((ch & 0x000FU) << shift);

    if (index < 4U)
    {
        AdcRegs.ADCCHSELSEQ1.all = (AdcRegs.ADCCHSELSEQ1.all & ~mask) | field;
    }
    else if (index < 8U)
    {
        AdcRegs.ADCCHSELSEQ2.all = (AdcRegs.ADCCHSELSEQ2.all & ~mask) | field;
    }
    else if (index < 12U)
    {
        AdcRegs.ADCCHSELSEQ3.all = (AdcRegs.ADCCHSELSEQ3.all & ~mask) | field;
    }
    else
    {
        AdcRegs.ADCCHSELSEQ4.all = (AdcRegs.ADCCHSELSEQ4.all & ~mask) | field;
    }
}

interrupt void adc_seq1_isr(void)
{
    uint16_t i;
    uint16_t n;

    n = adc_n_slots();
    for (i = 0U; i < n; i++)
    {
        adc_result[i] = *(&AdcMirror.ADCRESULT0 + i);
    }

    AdcRegs.ADCTRL2.bit.RST_SEQ1 = 1;
    AdcRegs.ADCST.bit.INT_SEQ1_CLR = 1;
    PieCtrlRegs.PIEACK.all = PIEACK_GROUP1;
}

void adc_init(void)
{
    uint16_t i;
    uint16_t n;

    n = adc_n_slots();

    EALLOW;
    SysCtrlRegs.HISPCP.all = ADC_HISPCP;
    EDIS;

    InitAdc();

    AdcRegs.ADCTRL1.bit.ACQ_PS = ADC_ACQ_PS;
    AdcRegs.ADCTRL1.bit.CPS = 0;
    AdcRegs.ADCTRL1.bit.CONT_RUN = 0;
    AdcRegs.ADCTRL1.bit.SEQ_OVRD = 0;
    AdcRegs.ADCTRL1.bit.SEQ_CASC = 1;

    AdcRegs.ADCTRL3.bit.ADCCLKPS = ADC_ADCCLKPS;
    AdcRegs.ADCTRL3.bit.SMODE_SEL = 0;

    for (i = 0U; i < n; i++)
    {
        adc_write_conv(i, (uint16_t)adc_slot_ch[i]);
    }
    AdcRegs.ADCMAXCONV.bit.MAX_CONV1 = (uint16_t)(n - 1U);

    AdcRegs.ADCTRL2.bit.EPWM_SOCA_SEQ1 = 1;
    AdcRegs.ADCTRL2.bit.INT_ENA_SEQ1 = 1;
    AdcRegs.ADCTRL2.bit.INT_MOD_SEQ1 = 0;
    AdcRegs.ADCTRL2.bit.RST_SEQ1 = 1;
    AdcRegs.ADCST.bit.INT_SEQ1_CLR = 1;

    EALLOW;
    PieVectTable.ADCINT = &adc_seq1_isr;
    EDIS;

    PieCtrlRegs.PIEIER1.bit.INTx6 = 1;
    PieCtrlRegs.PIEACK.all = PIEACK_GROUP1;
    IER |= M_INT1;
}

uint16_t adc_read(adc_ch_t ch)
{
    uint16_t i;
    uint16_t n;

    n = adc_n_slots();
    for (i = 0U; i < n; i++)
    {
        if (adc_slot_ch[i] == ch)
        {
            return (adc_result[i]);
        }
    }
    return (0U);
}

float adc_pin_voltage(uint16_t adc_code)
{
    /*
     * Board-level ADC scale only (drive.md): 0 V .. 3 V, 12-bit.
     * No schematic resistor divider is populated on IOUT_1 / PS_OUT /
     * IOUT_2, so this is the voltage at the ADC pin.
     *
     * Sensor engineering-unit conversion is implemented by the dedicated
     * current_sensor driver and is not part of this generic ADC function.
     */
    if (adc_code > 4095U)
    {
        adc_code = 4095U;
    }
    return (((float)adc_code * 3.0f) / 4096.0f);
}
