#ifndef __FXL6408_H__
#define __FXL6408_H__


#include <stdint.h>
#include "LogicAnalyzer_Board_Settings.h"
#include "hardware/i2c.h"


/************** Device I2C DATA ************/

//Defaults match the IES board rev 10 (ADDR pulled low, I2C1 on GPIO26/27).
//A board block in LogicAnalyzer_Board_Settings.h can override them.
#ifndef FXL6408_I2C_ADDRESS
#define FXL6408_I2C_ADDRESS         0x43
#endif
#ifndef I2C_PORT
#define I2C_PORT i2c1
#endif
#ifndef SDA_PIN
#define SDA_PIN 26
#endif
#ifndef SCL_PIN
#define SCL_PIN 27
#endif
//Per-transfer timeout, a missing or stuck device must never block the firmware
#define FXL6408_I2C_TIMEOUT_US      2000
//Expected value of the device ID bits (7:5) in register 0x01
#define FXL6408_DEVICE_ID           0xA0

/**************** Device Register *************/
#define FXL6408_DEVICE_ID_AND_CTRL_REG  0x01
#define FXL6408_IO_DIRECTION_REG        0x03
#define FXL6408_OUTPUT_STATE_REG        0x05
#define FXL6408_OUTOUT_HIGH_Z_REG       0x07
#define FXL6408_INPUT_DEFAULT_STATE_REG 0x09
#define FXL6408_PULL_ENABLE_REG         0x0B
#define FXL6408_PULL_DOWN_PULL_UP_REG   0x0D
#define FXL6408_INPUT_STATUS_REG        0x0F
#define FXL6408_INTERRUPT_MASK_REG      0x11
#define FXL6408_INTERRUPT_STATUS_REG    0x13

/*************** IO DIRECTION ****************/
#define FXL6408_DIR_INPUT          0
#define FXL6408_DIR_OUTPUT         1

/***************** IO STATE ******************/
#define FXL6408_GPIO_LOW            0
#define FXL6408_GPIO_HIGH           1

/***************** INTERRUPTS  ****************/

#define FXL6408_GPIO_INTERRUPT_ACTIVE 0
#define FXL6408_GPIO_INTERRUPT_NOT_ACTIVE 1

/*************** GPIO ADDRESSES (for internal decoding)**************/
typedef enum FXL6408_GPIO{
    FXL6408_GPIO_0 = 0x01,
    FXL6408_GPIO_1 = 0x02,
    FXL6408_GPIO_2 = 0x04,
    FXL6408_GPIO_3 = 0x08,
    FXL6408_GPIO_4 = 0x10,
    FXL6408_GPIO_5 = 0x20,
    FXL6408_GPIO_6 = 0x40,
    FXL6408_GPIO_7 = 0x80
}FXL6408_GPIO_t;

/************** FXL6408 REGISTER STATUS *************/

typedef struct fxl6408 {
    uint8_t device_id_and_ctrl_reg;
    uint8_t io_direction_reg;
    uint8_t output_state_reg;
    uint8_t output_high_z_reg;
    uint8_t input_default_state_reg;
    uint8_t pull_enable_reg;
    uint8_t pull_down_pull_up_reg;
    uint8_t input_status_reg;
    uint8_t interrupt_mask_reg;
    uint8_t interrupt_status_reg;
} fxl6408_t;


//All functions returning uint8_t return 0 on success and non-zero on error (except pinRead).
//This is just a simple library without usage of the input-irq line, as only outputs are 
//needed for the signal analyzer

uint8_t fxl6408_upload_settings(fxl6408_t *device);
uint8_t fxl6408_download_settings(fxl6408_t *device);
uint8_t fxl6408_init(fxl6408_t *device, uint8_t output_mask, uint8_t output_state);

uint8_t fxl6408_set_pin_io_dir(fxl6408_t *device, FXL6408_GPIO_t pin, uint8_t io_dir);
uint8_t fxl6408_pin_write(fxl6408_t *device, FXL6408_GPIO_t pin, uint8_t val);
uint8_t fxl6408_pinRead(fxl6408_t *device, FXL6408_GPIO_t pin);                         //returns the pin level (0/1), 0xFF on bus error

uint8_t fxl6408_read_register(uint8_t* outputPointer, uint8_t regaddr);
uint8_t fxl6408_write_register(uint8_t dataToWrite, uint8_t regaddr);



#endif
