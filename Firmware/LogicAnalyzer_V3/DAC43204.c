#include "DAC43204.h"

uint8_t dac43204_write_register(dac43204_t *device, uint8_t regaddr, uint16_t value){
    uint8_t stream[] = {regaddr, (uint8_t)(value >> 8), (uint8_t)value};
    return i2c_write_timeout_us(I2C_PORT, device->address, stream, 3, false, DAC43204_I2C_TIMEOUT_US) == 3 ? 0 : 1;
}

uint8_t dac43204_read_register(dac43204_t *device, uint8_t regaddr, uint16_t *value){
    uint8_t data[2];
    if (i2c_write_timeout_us(I2C_PORT, device->address, &regaddr, 1, true, DAC43204_I2C_TIMEOUT_US) != 1) return 1;
    if (i2c_read_timeout_us(I2C_PORT, device->address, data, 2, false, DAC43204_I2C_TIMEOUT_US) != 2) return 1;
    *value = ((uint16_t)data[0] << 8) | data[1];
    return 0;
}

uint8_t dac43204_init(dac43204_t *device, uint8_t channel_mask, uint8_t gain){

    device->address = 0;

    //Find the device by its ID
    for (uint8_t addr = DAC43204_I2C_ADDRESS_FIRST; addr <= DAC43204_I2C_ADDRESS_LAST; addr++) {
        uint16_t status;
        device->address = addr;
        if (!dac43204_read_register(device, DAC43204_GENERAL_STATUS_REG, &status) &&
            ((status >> 2) & 0x3F) == DAC43204_DEVICE_ID)
            break;
        device->address = 0;
    }

    if (!device->address) return 1;

    uint8_t result = 0;
    uint16_t common = DAC43204_EN_INT_REF;

    for (uint8_t ch = 0; ch < 4; ch++) {
        device->codes[ch] = 0;
        //Current outputs are never used
        common |= DAC43204_IOUT_PDN_BIT(ch);

        if (channel_mask & (1 << ch)) {
            //Gain and code are set while still powered down, so the output starts at the right value
            result |= dac43204_write_register(device, DAC43204_VOUT_CMP_CONFIG_REG(ch), (uint16_t)gain << DAC43204_GAIN_SHIFT);
            result |= dac43204_write_register(device, DAC43204_DATA_REG(ch), 0);
        }
        else
            common |= DAC43204_VOUT_PDN_HIZ << DAC43204_VOUT_PDN_SHIFT(ch);
    }

    device->common_config = common;
    result |= dac43204_write_register(device, DAC43204_COMMON_CONFIG_REG, common);

    if (result) device->address = 0;
    return result;
}

uint8_t dac43204_set_code(dac43204_t *device, uint8_t channel, uint8_t code){
    if (!device->address || channel > 3) return 1;
    //8 bit code is left aligned in bits 15:8
    if (dac43204_write_register(device, DAC43204_DATA_REG(channel), (uint16_t)code << 8)) return 1;
    device->codes[channel] = code;
    return 0;
}
