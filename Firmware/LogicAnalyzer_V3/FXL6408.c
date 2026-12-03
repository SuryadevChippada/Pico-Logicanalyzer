#include <FXL6408.h>

//NOTE: the I2C bus itself (i2c_init + pin functions) is initialized by the board HAL
//(LogicAnalyzer_Banks.c), because the bus is shared with the DAC43204.

//upload all writable registers from struct into device
uint8_t fxl6408_upload_settings(fxl6408_t *device){
    uint8_t result = 0;
    //Order matters for glitch-free outputs: levels first, then direction, then release high-Z
    result |= fxl6408_write_register(device->output_state_reg, FXL6408_OUTPUT_STATE_REG);
    result |= fxl6408_write_register(device->io_direction_reg, FXL6408_IO_DIRECTION_REG);
    result |= fxl6408_write_register(device->output_high_z_reg, FXL6408_OUTOUT_HIGH_Z_REG);
    result |= fxl6408_write_register(device->input_default_state_reg, FXL6408_INPUT_DEFAULT_STATE_REG);
    result |= fxl6408_write_register(device->pull_enable_reg, FXL6408_PULL_ENABLE_REG);
    result |= fxl6408_write_register(device->pull_down_pull_up_reg, FXL6408_PULL_DOWN_PULL_UP_REG);
    result |= fxl6408_write_register(device->interrupt_mask_reg, FXL6408_INTERRUPT_MASK_REG);

    return result;
}

uint8_t fxl6408_download_settings(fxl6408_t *device){
    uint8_t result = 0;
    result |= fxl6408_read_register(&device->device_id_and_ctrl_reg, FXL6408_DEVICE_ID_AND_CTRL_REG);
    result |= fxl6408_read_register(&device->io_direction_reg, FXL6408_IO_DIRECTION_REG);
    result |= fxl6408_read_register(&device->output_state_reg, FXL6408_OUTPUT_STATE_REG);
    result |= fxl6408_read_register(&device->output_high_z_reg, FXL6408_OUTOUT_HIGH_Z_REG);
    result |= fxl6408_read_register(&device->input_default_state_reg, FXL6408_INPUT_DEFAULT_STATE_REG);
    result |= fxl6408_read_register(&device->pull_enable_reg, FXL6408_PULL_ENABLE_REG);
    result |= fxl6408_read_register(&device->pull_down_pull_up_reg, FXL6408_PULL_DOWN_PULL_UP_REG);
    result |= fxl6408_read_register(&device->input_status_reg, FXL6408_INPUT_STATUS_REG);
    result |= fxl6408_read_register(&device->interrupt_mask_reg, FXL6408_INTERRUPT_MASK_REG);
    result |= fxl6408_read_register(&device->interrupt_status_reg, FXL6408_INTERRUPT_STATUS_REG);

    return result;
}


//initialize i2c breakout for operation
//output_mask: pins driven as outputs, output_state: their initial levels.
//All other pins stay inputs with pull-downs and high-Z outputs (the chip's reset state).
//Returns non-zero if the device does not answer or reports a wrong ID.
uint8_t fxl6408_init(fxl6408_t *device, uint8_t output_mask, uint8_t output_state){

    uint8_t id;
    if (fxl6408_read_register(&id, FXL6408_DEVICE_ID_AND_CTRL_REG)) return 1;
    if ((id & 0xE0) != FXL6408_DEVICE_ID) return 2;

    device->device_id_and_ctrl_reg  = id;
    device->io_direction_reg        = output_mask;
    device->output_state_reg        = output_state & output_mask;
    device->output_high_z_reg       = (uint8_t)~output_mask;
    device->input_default_state_reg = 0x00;
    device->pull_enable_reg         = (uint8_t)~output_mask;
    device->pull_down_pull_up_reg   = 0x00;
    device->input_status_reg        = 0x00;
    device->interrupt_mask_reg      = 0xFF;
    device->interrupt_status_reg    = 0x00;

    return fxl6408_upload_settings(device);
}


uint8_t fxl6408_set_pin_io_dir(fxl6408_t *device, FXL6408_GPIO_t pin, uint8_t io_dir){
    //check for single bit mask used
    if ((pin == 0) || (pin & (pin - 1))) return 1;

    //update device struct, an output must also leave high-Z
    if (io_dir == FXL6408_DIR_OUTPUT) {
        device->io_direction_reg |= pin;
        device->output_high_z_reg &= ~pin;
    } else {
        device->io_direction_reg &= ~pin;
        device->output_high_z_reg |= pin;
    }

    //write device struct to device
    uint8_t result = fxl6408_write_register(device->io_direction_reg, FXL6408_IO_DIRECTION_REG);
    result |= fxl6408_write_register(device->output_high_z_reg, FXL6408_OUTOUT_HIGH_Z_REG);
    return result;
}

uint8_t fxl6408_pin_write(fxl6408_t *device, FXL6408_GPIO_t pin, uint8_t val){
    if ((pin == 0) || (pin & (pin - 1))) return 1;

    if (val == FXL6408_GPIO_HIGH) device->output_state_reg |= pin;
    else device->output_state_reg &= ~pin;

    return fxl6408_write_register(device->output_state_reg, FXL6408_OUTPUT_STATE_REG);
}


uint8_t fxl6408_pinRead(fxl6408_t *device, FXL6408_GPIO_t pin){
    if ((pin == 0) || (pin & (pin - 1))) return 0xFF;

    if (fxl6408_read_register(&device->input_status_reg, FXL6408_INPUT_STATUS_REG)) return 0xFF;

    return (device->input_status_reg & pin) ? 1 : 0;
}


// blocking with timeout, a missing device NACKs and returns an error immediately
uint8_t fxl6408_read_register(uint8_t* outputPointer, uint8_t regaddr){

    // Write register address, keep control of the bus (repeated start)
    if (i2c_write_timeout_us(I2C_PORT, FXL6408_I2C_ADDRESS, &regaddr, 1, true, FXL6408_I2C_TIMEOUT_US) != 1) return 1;

    // Read one byte
    if (i2c_read_timeout_us(I2C_PORT, FXL6408_I2C_ADDRESS, outputPointer, 1, false, FXL6408_I2C_TIMEOUT_US) != 1) return 1;

    return 0;
}


uint8_t fxl6408_write_register(uint8_t dataToWrite, uint8_t regaddr){
    uint8_t writestream[] = {regaddr, dataToWrite};
    return i2c_write_timeout_us(I2C_PORT, FXL6408_I2C_ADDRESS, writestream, 2, false, FXL6408_I2C_TIMEOUT_US) == 2 ? 0 : 1;
}
