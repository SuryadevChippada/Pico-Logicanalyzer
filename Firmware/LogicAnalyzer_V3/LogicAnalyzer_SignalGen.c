#include "LogicAnalyzer_SignalGen.h"
#include "LogicAnalyzer_Banks.h"
#include "LogicAnalyzer.pio.h"
#include <string.h>
#include "hardware/pio.h"
#include "hardware/dma.h"
#include "hardware/clocks.h"
#include "hardware/irq.h"
#include "hardware/gpio.h"

//RP2350 has a third PIO that the capture engine never touches.
//Note: on RP2040 boards pio1 is shared with the fast trigger capture, don't run both at once.
#if NUM_PIOS > 2
    #define SIGNAL_PIO pio2
#else
    #define SIGNAL_PIO pio1
#endif

extern const uint8_t pinMap[];

static uint32_t signalBuffer[SIGNAL_BUFFER_SAMPLES] __attribute__((aligned(4)));

static int sm = -1;
static int dmaChannel = -1;
static uint offset;
static uint32_t pinMask;
static uint32_t playLength;
static uint32_t actualFrequency;
static volatile uint16_t loopsLeft;     //remaining loops, 0 = infinite
static volatile bool running = false;

SIGGEN_RESULT siggen_write(uint32_t sampleOffset, const uint8_t* data, uint32_t sampleCount)
{
    if(sampleCount == 0 || sampleOffset + sampleCount > SIGNAL_BUFFER_SAMPLES)
        return SIGGEN_ERR_PARAM;

    //Data arrives little endian, same as the RP2350
    memcpy(&signalBuffer[sampleOffset], data, sampleCount * 4);
    return SIGGEN_OK;
}

//Note: loops are restarted from the IRQ, leaves a gap of a few hundred ns between loops at
//high rates. Chain a second DMA channel that rewrites the read address if seamless loops matter.
static void siggen_dma_handler()
{
    if(!(dma_hw->ints1 & (1u << dmaChannel)))
        return;

    dma_hw->ints1 = 1u << dmaChannel;

    if(loopsLeft == 1)
    {
        running = false;    //pins keep the last sample until stopped
        return;
    }

    if(loopsLeft > 1)
        loopsLeft--;

    dma_channel_set_read_addr(dmaChannel, signalBuffer, true);
}

SIGGEN_RESULT siggen_start(uint32_t frequency, uint32_t sampleCount, uint16_t loops)
{
    siggen_stop();

    if(sampleCount == 0 || sampleCount > SIGNAL_BUFFER_SAMPLES || frequency == 0)
        return SIGGEN_ERR_PARAM;

    uint32_t sysClock = clock_get_hz(clk_sys);
    uint32_t cycles = (sysClock + frequency / 2) / frequency;

    if(cycles < SIGNAL_MIN_CYCLES)
        return SIGGEN_ERR_PARAM;

    uint8_t outputBanks = banks_get_direction();

    if(!outputBanks)
        return SIGGEN_ERR_NO_OUTPUT;

    //The PIO OUT pin range is consecutive, so the output channels must be too
    pinMask = 0;
    for(int ch = 0; ch < BANK_COUNT * CHANNELS_PER_BANK; ch++)
    {
        if(!banks_channel_is_output(ch))
            continue;

        if(pinMap[ch] != INPUT_PIN_BASE + ch)
            return SIGGEN_ERR_PINS;

        pinMask |= 1u << pinMap[ch];
    }

    sm = pio_claim_unused_sm(SIGNAL_PIO, false);
    if(sm < 0)
        return SIGGEN_ERR_BUSY;

    if(!pio_can_add_program(SIGNAL_PIO, &SIGNAL_OUT_program))
    {
        pio_sm_unclaim(SIGNAL_PIO, sm);
        sm = -1;
        return SIGGEN_ERR_BUSY;
    }

    dmaChannel = dma_claim_unused_channel(false);
    if(dmaChannel < 0)
    {
        pio_sm_unclaim(SIGNAL_PIO, sm);
        sm = -1;
        return SIGGEN_ERR_BUSY;
    }

    offset = pio_add_program(SIGNAL_PIO, &SIGNAL_OUT_program);

    //Hand the output pins to the PIO, first sample is preset so the pins don't glitch
    pio_sm_set_pins_with_mask(SIGNAL_PIO, sm, signalBuffer[0] << INPUT_PIN_BASE, pinMask);
    pio_sm_set_pindirs_with_mask(SIGNAL_PIO, sm, pinMask, pinMask);

    for(int pin = 0; pin < 32; pin++)
        if(pinMask & (1u << pin))
            pio_gpio_init(SIGNAL_PIO, pin);

    pio_sm_config cfg = SIGNAL_OUT_program_get_default_config(offset);
    sm_config_set_out_pins(&cfg, INPUT_PIN_BASE, BANK_COUNT * CHANNELS_PER_BANK);
    sm_config_set_out_shift(&cfg, true, true, 32);
    sm_config_set_fifo_join(&cfg, PIO_FIFO_JOIN_TX);
    sm_config_set_clkdiv_int_frac(&cfg, 1, 0);
    pio_sm_init(SIGNAL_PIO, sm, offset, &cfg);

    //Load the delay into Y and leave the OSR empty for the autopull
    pio_sm_put_blocking(SIGNAL_PIO, sm, cycles - SIGNAL_MIN_CYCLES);
    pio_sm_exec(SIGNAL_PIO, sm, pio_encode_pull(false, true));
    pio_sm_exec(SIGNAL_PIO, sm, pio_encode_mov(pio_y, pio_osr));
    pio_sm_exec(SIGNAL_PIO, sm, pio_encode_out(pio_null, 32));

    playLength = sampleCount;
    actualFrequency = sysClock / cycles;
    loopsLeft = loops;
    running = true;

    dma_channel_config dmaCfg = dma_channel_get_default_config(dmaChannel);
    channel_config_set_transfer_data_size(&dmaCfg, DMA_SIZE_32);
    channel_config_set_read_increment(&dmaCfg, true);
    channel_config_set_write_increment(&dmaCfg, false);
    channel_config_set_dreq(&dmaCfg, pio_get_dreq(SIGNAL_PIO, sm, true));
    dma_channel_configure(dmaChannel, &dmaCfg, &SIGNAL_PIO->txf[sm], signalBuffer, playLength, false);

    dma_channel_set_irq1_enabled(dmaChannel, true);
    irq_set_exclusive_handler(DMA_IRQ_1, siggen_dma_handler);
    irq_set_enabled(DMA_IRQ_1, true);

    dma_channel_start(dmaChannel);
    pio_sm_set_enabled(SIGNAL_PIO, sm, true);

    return SIGGEN_OK;
}

void siggen_stop()
{
    if(sm < 0)
        return;

    running = false;
    pio_sm_set_enabled(SIGNAL_PIO, sm, false);

    dma_channel_set_irq1_enabled(dmaChannel, false);
    irq_set_enabled(DMA_IRQ_1, false);
    irq_remove_handler(DMA_IRQ_1, siggen_dma_handler);
    dma_channel_abort(dmaChannel);
    dma_hw->ints1 = 1u << dmaChannel;
    dma_channel_unclaim(dmaChannel);
    dmaChannel = -1;

    pio_sm_clear_fifos(SIGNAL_PIO, sm);
    pio_remove_program(SIGNAL_PIO, &SIGNAL_OUT_program, offset);
    pio_sm_unclaim(SIGNAL_PIO, sm);
    sm = -1;

    //Back to the idle state of an output bank: SIO, driven low
    for(int pin = 0; pin < 32; pin++)
    {
        if(pinMask & (1u << pin))
        {
            gpio_init(pin);
            gpio_put(pin, 0);
            gpio_set_dir(pin, GPIO_OUT);
        }
    }
}

bool siggen_is_running() { return running; }
uint32_t siggen_actual_frequency() { return actualFrequency; }
