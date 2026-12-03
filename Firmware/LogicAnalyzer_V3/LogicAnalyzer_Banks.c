#include "LogicAnalyzer_Banks.h"
#include "LogicAnalyzer_SignalGen.h"
#include "hardware/gpio.h"

#ifdef HAS_BANK_HAL
    #include "FXL6408.h"
    #include "DAC43204.h"

    //FXL6408 pin driving the TXV0108 DIR of each bank (netlist: DIR 0 = GPIO5, DIR 1 = GPIO4, DIR 2 = GPIO3)
    static const FXL6408_GPIO_t bankDirPin[BANK_COUNT] = { FXL6408_GPIO_5, FXL6408_GPIO_4, FXL6408_GPIO_3 };
    //DAC channel feeding the LDO of each bank (netlist: DAC_OUT1 = OUT1, DAC_OUT2 = OUT0, DAC_OUT3 = OUT2)
    static const uint8_t bankDacChannel[BANK_COUNT] = { 1, 0, 2 };

    static fxl6408_t expander;
    static dac43204_t dac;
#endif

extern const uint8_t pinMap[];

static bool expanderOk = false;
static bool dacOk = false;
static uint8_t directionMask = 0;
static uint16_t bankVoltage[BANK_COUNT] = { 0, 0, 0 };

uint8_t banks_voltage_to_code(uint16_t millivolts)
{
    if(millivolts >= BANK_LDO_TOP_MV)
        return 0;

    uint32_t code = ((uint32_t)(BANK_LDO_TOP_MV - millivolts) * 256 + BANK_DAC_FS_MV / 2) / BANK_DAC_FS_MV;
    return code > 255 ? 255 : (uint8_t)code;
}

void banks_init()
{
    directionMask = 0;

    #ifdef HAS_BANK_HAL

        i2c_init(I2C_PORT, 100 * 1000);
        gpio_set_function(SDA_PIN, GPIO_FUNC_I2C);
        gpio_set_function(SCL_PIN, GPIO_FUNC_I2C);
        gpio_pull_up(SDA_PIN);
        gpio_pull_up(SCL_PIN);

        //Safe power-up: every bank in capture direction (target drives the RP2350)
        uint8_t dirPins = 0;
        uint8_t dirLevels = 0;
        for(int bank = 0; bank < BANK_COUNT; bank++)
        {
            dirPins |= bankDirPin[bank];
            if(BANK_DIR_CAPTURE_LEVEL)
                dirLevels |= bankDirPin[bank];
        }

        expanderOk = fxl6408_init(&expander, dirPins, dirLevels) == 0;
        dacOk = dac43204_init(&dac, 0x07, DAC43204_GAIN_INT_REF_2X) == 0;

        for(int bank = 0; bank < BANK_COUNT; bank++)
            banks_set_voltage(bank, BANK_DEFAULT_MV);

    #endif
}

BANK_RESULT banks_set_voltage(uint8_t bank, uint16_t millivolts)
{
    if(bank >= BANK_COUNT || millivolts < BANK_MIN_MV || millivolts > BANK_MAX_MV)
        return BANK_ERR_PARAM;

    #ifdef HAS_BANK_HAL

        if(!dacOk)
            return BANK_ERR_DEVICE;

        if(dac43204_set_code(&dac, bankDacChannel[bank], banks_voltage_to_code(millivolts)))
            return BANK_ERR_DEVICE;

        bankVoltage[bank] = millivolts;
        return BANK_OK;

    #else
        return BANK_ERR_UNSUPPORTED;
    #endif
}

//Bank pins in output direction idle low (SIO), the signal generator takes them over while playing
static void configure_bank_pins(uint8_t bank, bool output)
{
    for(int ch = bank * CHANNELS_PER_BANK; ch < (bank + 1) * CHANNELS_PER_BANK; ch++)
    {
        uint8_t pin = pinMap[ch];

        if(output)
        {
            gpio_init(pin);
            gpio_put(pin, 0);
            gpio_set_dir(pin, GPIO_OUT);
        }
        else
            gpio_deinit(pin);
    }
}

BANK_RESULT banks_set_direction(uint8_t outputMask)
{
    outputMask &= (1 << BANK_COUNT) - 1;

    #ifdef HAS_BANK_HAL
        //Never drive the RP2350 pins while the level shifter may still drive them
        if(outputMask && !expanderOk)
            return BANK_ERR_DEVICE;
    #endif

    if(outputMask == directionMask)
        return BANK_OK;

    //The generator owns the output pins, stop it before touching them
    siggen_stop();

    BANK_RESULT result = BANK_OK;

    for(int bank = 0; bank < BANK_COUNT; bank++)
    {
        uint8_t bit = 1 << bank;
        bool wasOutput = directionMask & bit;
        bool isOutput = outputMask & bit;

        if(wasOutput == isOutput)
            continue;

        if(isOutput)
        {
            //To output: level shifter first (B to A), then the RP2350 drives
            #ifdef HAS_BANK_HAL
                if(fxl6408_pin_write(&expander, bankDirPin[bank], !BANK_DIR_CAPTURE_LEVEL))
                {
                    result = BANK_ERR_DEVICE;
                    continue;
                }
            #endif
            configure_bank_pins(bank, true);
            directionMask |= bit;
        }
        else
        {
            //To input: release the RP2350 pins first, then let the target drive
            configure_bank_pins(bank, false);
            directionMask &= ~bit;
            #ifdef HAS_BANK_HAL
                if(fxl6408_pin_write(&expander, bankDirPin[bank], BANK_DIR_CAPTURE_LEVEL))
                    result = BANK_ERR_DEVICE;
            #endif
        }
    }

    return result;
}

uint8_t banks_get_direction() { return directionMask; }
uint16_t banks_get_voltage(uint8_t bank) { return bank < BANK_COUNT ? bankVoltage[bank] : 0; }
bool banks_expander_ok() { return expanderOk; }
bool banks_dac_ok() { return dacOk; }
bool banks_channel_is_output(uint8_t channel) { return channel < BANK_COUNT * CHANNELS_PER_BANK && (directionMask & (1 << (channel / CHANNELS_PER_BANK))); }
