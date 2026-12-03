#ifndef __ANALYZER_SIGNALGEN__
#define __ANALYZER_SIGNALGEN__

#include "LogicAnalyzer_Board_Settings.h"

//Signal generation engine: plays a pattern buffer through DMA -> PIO on the channels of the
//banks configured as outputs. One sample = 32 bit word, bit N = channel N + 1.

#define SIGNAL_BUFFER_SAMPLES 4096
//Maximum samples carried by one upload frame (keeps escaped frames below the receive buffer size)
#define SIGNAL_CHUNK_SAMPLES 32
//Minimum PIO cycles per sample (see SIGNAL_OUT program)
#define SIGNAL_MIN_CYCLES 3

typedef enum
{
    SIGGEN_OK = 0,
    SIGGEN_ERR_PARAM,       //bad length / frequency / offset
    SIGGEN_ERR_NO_OUTPUT,   //no bank is configured as output
    SIGGEN_ERR_PINS,        //output channels are not on consecutive GPIOs on this board
    SIGGEN_ERR_BUSY         //no free PIO state machine / DMA channel

} SIGGEN_RESULT;

SIGGEN_RESULT siggen_write(uint32_t offset, const uint8_t* data, uint32_t sampleCount);
SIGGEN_RESULT siggen_start(uint32_t frequency, uint32_t sampleCount, uint16_t loops);
void siggen_stop();
bool siggen_is_running();
uint32_t siggen_actual_frequency();

#endif
