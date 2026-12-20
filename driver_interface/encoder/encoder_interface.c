#include <stdint.h>
#include "encoder_interface.h"
#include "gpio_interface.h"
#include "../timer/timer_interface.h"
#include "DSP28x_Project.h"

static float enc_ex_deg;
static float enc_in_deg;

/*  external encoder deg min,max    163.21  254.44
 internal encoder deg min,max    14.78   67.54
 */
#define ENC_INTERNAL_OFFSET 314
#define ENC_EXTERNAL_OFFSET 208.825

#define ENCODER_TASK_INTERVAL_TIME  1

static const uint16_t encoder_clk_pin[ENC_CHANNEL_COUNT] = {
    PIN_ENC1_CLK,
    PIN_ENC2_CLK
};

static const uint16_t encoder_data_pin[ENC_CHANNEL_COUNT] = {
    PIN_ENC1_DATA,
    PIN_ENC2_DATA
};

void encoder_init(void)
{
    gpio_write(encoder_clk_pin[ENC_EXTERNAL], ENC_GPIO_HIGH);
    gpio_write(encoder_clk_pin[ENC_INTERNAL], ENC_GPIO_HIGH);
}

static float encoder_convert_to_deg(uint32_t encoder_raw)
{
    uint32_t temp;
    float deg;

    temp = encoder_raw * ENC_DEGREE_FULL_ROTATION;
    deg = (float)temp / (float)ENC_MAX_RAW_VALUE;

    return (deg);
}

void encoder_read_task(void)
{
    uint32_t counts;
    uint16_t i;
    uint16_t j;
    uint16_t clk_pin;
    uint16_t data_pin;
    float deg;
    uint32_t now ;
    static uint32_t enc_test_step_tick = 0U;

    now = timer_tick();
    if ((now - enc_test_step_tick) < ENCODER_TASK_INTERVAL_TIME)
    {
        return;
    }
    enc_test_step_tick = now;
    for (j = 0U; j < ENC_CHANNEL_COUNT; ++j)
    {
        clk_pin = encoder_clk_pin[j];
        data_pin = encoder_data_pin[j];
        counts = 0UL;

        for (i = 0U; i < ENC_BIT_COUNT; i++)
        {
            gpio_write(clk_pin, ENC_GPIO_LOW);
            DELAY_US(ENC_CLK_HALF_US);
            gpio_write(clk_pin, ENC_GPIO_HIGH);
            DELAY_US(ENC_CLK_HALF_US);
            counts = (counts << 1U) | (uint32_t)gpio_read(data_pin);
        }

        deg = encoder_convert_to_deg(counts);
        if (j == ENC_EXTERNAL)
        {
            enc_ex_deg = (-1.0f) * (deg - ENC_EXTERNAL_OFFSET);
        }
        else
        {
            enc_in_deg = deg - ENC_INTERNAL_OFFSET;

        }
    }
}
float encoder_get_data(uint16_t enc_id)
{
    float enc_deg = 0.0f;
    if (enc_id == ENC_EXTERNAL)
    {
        enc_deg = enc_ex_deg;
    }
    else
    {
        enc_deg = enc_in_deg;
    }

    return (enc_deg);
}
