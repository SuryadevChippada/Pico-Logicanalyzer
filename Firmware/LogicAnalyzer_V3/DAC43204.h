#ifndef __DAC43204_H__
#define __DAC43204_H__

#include <stdint.h>
#include "LogicAnalyzer_Board_Settings.h"
#include "hardware/i2c.h"

#ifndef I2C_PORT
#define I2C_PORT i2c1
#endif

//TI DAC43204: 4 channel, 8 bit smart DAC (datasheet SLASEX3A)
//I2C address is 1001xxx, set by the A0 pin: AGND 0x48, VDD 0x49, SDA 0x4A, SCL 0x4B.
//On the IES board rev 10 A0 is left unconnected, so all four addresses are probed.
#define DAC43204_I2C_ADDRESS_FIRST  0x48
#define DAC43204_I2C_ADDRESS_LAST   0x4B
#define DAC43204_I2C_TIMEOUT_US     2000

/**************** Device Registers (16 bit, MSB first) *************/
//Per channel registers are ordered DAC-3 first, so index with (3 - channel)
#define DAC43204_VOUT_CMP_CONFIG_REG(ch)  (0x03 + 6 * (3 - (ch)))
#define DAC43204_DATA_REG(ch)             (0x19 + (3 - (ch)))
#define DAC43204_COMMON_CONFIG_REG        0x1F
#define DAC43204_COMMON_TRIGGER_REG       0x20
#define DAC43204_GENERAL_STATUS_REG       0x22

/**************** Field values *************/
#define DAC43204_GAIN_EXT_REF_1X    0
#define DAC43204_GAIN_VDD_1X        1
#define DAC43204_GAIN_INT_REF_1_5X  2
#define DAC43204_GAIN_INT_REF_2X    3
#define DAC43204_GAIN_INT_REF_3X    4
#define DAC43204_GAIN_INT_REF_4X    5
#define DAC43204_GAIN_SHIFT         10

#define DAC43204_EN_INT_REF         (1 << 12)
//COMMON-CONFIG: VOUT-PDN-X is 2 bits at (10 - 3X), IOUT-PDN-X is 1 bit at (9 - 3X)
#define DAC43204_VOUT_PDN_SHIFT(ch) (10 - 3 * (ch))
#define DAC43204_IOUT_PDN_BIT(ch)   (1 << (9 - 3 * (ch)))
#define DAC43204_VOUT_PDN_HIZ       3

//GENERAL-STATUS: DEVICE-ID in bits 7:2
#define DAC43204_DEVICE_ID          0x03

typedef struct dac43204 {
    uint8_t address;        //detected I2C address, 0 if not found
    uint16_t common_config; //shadow of COMMON-CONFIG
    uint8_t codes[4];       //last written code per channel
} dac43204_t;

//All functions return 0 on success, non-zero on error.

//Probes the bus, powers on the channels in channel_mask with the given gain and code 0.
//Channels outside the mask stay powered down (Hi-Z).
uint8_t dac43204_init(dac43204_t *device, uint8_t channel_mask, uint8_t gain);
uint8_t dac43204_set_code(dac43204_t *device, uint8_t channel, uint8_t code);

uint8_t dac43204_read_register(dac43204_t *device, uint8_t regaddr, uint16_t *value);
uint8_t dac43204_write_register(dac43204_t *device, uint8_t regaddr, uint16_t value);

#endif
