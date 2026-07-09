#include <FXL6408.h>


/*
    stdio_init_all();

    // Initialize I2C at 400 kHz
    i2c_init(I2C_PORT, 400 * 1000);

    // Assign the pins to the I2C peripheral
    gpio_set_function(SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(SCL_PIN, GPIO_FUNC_I2C);

    // Enable the internal pull-ups (external pull-ups are recommended)
    gpio_pull_up(SDA_PIN);
    gpio_pull_up(SCL_PIN);

*/




//upload all registers from struct into device
uint8_t fxl6408_upload_settings(fxl6408_t *device){
    uint8_t result = 0;
    result |= fxl6408_write_register(device->device_id_and_ctrl_reg, FXL6408_DEVICE_ID_AND_CTRL_REG);
    result |= fxl6408_write_register(device->io_direction_reg, FXL6408_IO_DIRECTION_REG);
    result |= fxl6408_write_register(device->output_state_reg, FXL6408_OUTPUT_STATE_REG);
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
uint8_t fxl6408_init(fxl6408_t *device){
    device->io_direction_reg        = 0xFF;
    device->output_state_reg        = 0x00;
    device->output_high_z_reg       = 0x03;
    device->input_default_state_reg = 0x00;
    device->pull_enable_reg         = 0x00;
    device->pull_down_pull_up_reg   = 0x00;
    device->device_id_and_ctrl_reg  = 0xA0;
    device->input_status_reg        = 0x00;
    device->interrupt_mask_reg      = 0xFF;
    device->interrupt_status_reg    = 0x00;
    
    fxl6408_upload_settings(device);

}




uint8_t fxl6408_set_pin_io_dir(fxl6408_t *device, FXL6408_GPIO_t pin, uint8_t io_dir){
    //check for single bit mask used
    if ((pin == 0) || (pin & (pin - 1))) return 1;

    //update device struct
    if (io_dir == FXL6408_DIR_OUTPUT) device->io_direction_reg |= pin;
    else device->io_direction_reg &= ~pin;

    //write device struct to device
    return fxl6408_write_register(device->io_direction_reg, FXL6408_IO_DIRECTION_REG);
}

uint8_t fxl6408_pin_write(fxl6408_t *device, FXL6408_GPIO_t pin, uint8_t val){
    if ((pin == 0) || (pin & (pin - 1))) return 1;

    if (val == FXL6408_GPIO_HIGH) device->output_state_reg |= pin;
    else device->output_state_reg &= ~pin;

    return fxl6408_write_register(device->output_state_reg, FXL6408_OUTPUT_STATE_REG);
}


uint8_t fxl6408_pinRead(fxl6408_t *device, FXL6408_GPIO_t pin){
    if ((pin == 0) || (pin & (pin - 1))) return 0;

    if (fxl6408_read_register(&device->input_status_reg, FXL6408_INPUT_STATUS_REG)) return 1;

    return 0;
}




// implement read/ write blocking at first, only go to non-blocking if needed
uint8_t fxl6408_read_register(uint8_t* outputPointer, uint8_t regaddr){

    // Write register address, but keep control of the bus
    int8_t result = i2c_write_blocking(I2C_PORT, FXL6408_I2C_ADDRESS, &regaddr, 1, true);

    // Read one byte
    result |= i2c_read_blocking(I2C_PORT, FXL6408_I2C_ADDRESS, outputPointer, 1, false);

    return result;
}


uint8_t fxl6408_write_register(uint8_t dataToWrite, uint8_t regaddr){
    uint8_t writestream[] = {regaddr, dataToWrite};
    int8_t result = i2c_write_blocking(I2C_PORT, FXL6408_I2C_ADDRESS, &writestream, 2, true);
    return result;
}