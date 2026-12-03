#ifndef __ANALYZER_BANKS__
#define __ANALYZER_BANKS__

#include "LogicAnalyzer_Board_Settings.h"

//Board HAL: logic voltage and direction of the 3 banks of 8 channels.
//On boards without HAS_BANK_HAL only the direction of the RP2350 pins is handled.

#define BANK_COUNT 3
#define CHANNELS_PER_BANK 8

//Accepted voltage range (mV). The LDO cannot go below its 1.225 V feedback voltage.
#define BANK_MIN_MV 1200
#define BANK_MAX_MV 3300
#define BANK_DEFAULT_MV 3300

//Calibration knobs. IES rev 10 LDO network (R16 = R18 = 50k, R17 = 71.967k, Vfb = 1.2246 V):
//VREF = BANK_LDO_TOP_MV - Vdac, with Vdac = code * BANK_DAC_FS_MV / 256 (internal 1.21 V ref, gain 2x).
//Measure and adjust these two values on the real board.
#define BANK_LDO_TOP_MV 3300
#define BANK_DAC_FS_MV 2420

//TXV0108 DIR level that makes the target side (A) drive the RP2350 side (B). DIR high = A to B.
#define BANK_DIR_CAPTURE_LEVEL 1

typedef enum
{
    BANK_OK = 0,
    BANK_ERR_PARAM,     //invalid bank / value
    BANK_ERR_DEVICE,    //the I2C device is missing or did not answer
    BANK_ERR_UNSUPPORTED //the board has no bank HAL

} BANK_RESULT;

void banks_init();
BANK_RESULT banks_set_voltage(uint8_t bank, uint16_t millivolts);
BANK_RESULT banks_set_direction(uint8_t outputMask);
uint8_t banks_get_direction();
uint16_t banks_get_voltage(uint8_t bank);
bool banks_expander_ok();
bool banks_dac_ok();
bool banks_channel_is_output(uint8_t channel);
uint8_t banks_voltage_to_code(uint16_t millivolts);

#endif
