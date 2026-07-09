/*
  © 2025 Microchip Technology Inc. and its subsidiaries

  Subject to your compliance with these terms, you may use this Microchip 
  software and any derivatives of this software. You must retain the above
  copyright notice with any redistribution of this software and the following
  disclaimers. It is your responsibility to comply with third party license
  terms applicable to your use of third party software (including open source
  software) that may accompany this Microchip software. THIS SOFTWARE IS
  SUPPLIED BY MICROCHIP "AS IS". NO WARRANTIES, WHETHER EXPRESS, IMPLIED OR
  STATUTORY, APPLY TO THIS SOFTWARE, INCLUDING ANY IMPLIED WARRANTIES OF 
  NON-INFRINGEMENT, MERCHANTABILITY, AND FITNESS FOR A PARTICULAR PURPOSE.
  IN NO EVENT WILL MICROCHIP BE LIABLE FOR ANY INDIRECT, SPECIAL, PUNITIVE,
  INCIDENTAL OR CONSEQUENTIAL LOSS, DAMAGE, COST OR EXPENSE OF ANY KIND
  WHATSOEVER RELATED TO THIS SOFTWARE, HOWEVER CAUSED, EVEN IF MICROCHIP HAS
  BEEN ADVISED OF THE POSSIBILITY OR THE DAMAGES ARE FORESEEABLE. TO THE
  FULLEST EXTENT ALLOWED BY LAW, MICROCHIP'S TOTAL LIABILITY ON ALL CLAIMS
  IN ANY WAY RELATED TO THIS SOFTWARE WILL NOT EXCEED THE AMOUNT OF FEES, IF
  ANY, THAT YOU HAVE PAID DIRECTLY TO MICROCHIP FOR THIS SOFTWARE.
*/

// *****************************************************************************
// *****************************************************************************
// Section: Included Files
// *****************************************************************************
// *****************************************************************************

#include <stdio.h>
#include "app_sensor_thread.h"
#include "definitions.h"
#include "MCP4XCXFX.h"

// *****************************************************************************
// *****************************************************************************
// Section: Global Data Definitions
// *****************************************************************************
// *****************************************************************************


// *****************************************************************************
/* Application Data

  Summary:
    Holds application data

  Description:
    This structure holds the application's data.

  Remarks:
    This structure should be initialized by the APP_SENSOR_THREAD_Initialize function.

    Application strings and buffers are be defined outside this structure.
 */

MCP4XCXFX_DEVICE_CONTEXT deviceContext;
MCP4XCXFX_DEVICE_INIT deviceInit;

// *****************************************************************************
// *****************************************************************************
// Section: Application Callback Functions
// *****************************************************************************
// *****************************************************************************


// *****************************************************************************
// *****************************************************************************
// Section: Application Local Functions
// *****************************************************************************
// *****************************************************************************

/*
//used for spi devices
void enableCS_PA18(void){ GPIO_PA18_Clear(); }
void disableCS_PA18(void){ GPIO_PA18_Set(); }
*/
// *****************************************************************************
// *****************************************************************************
// Section: Application Initialization and State Machine Functions
// *****************************************************************************
// *****************************************************************************

/*******************************************************************************
  Function:
    void APP_SENSOR_THREAD_Initialize ( void )

  Remarks:
    See prototype in app_sensor_thread.h.
 */

void APP_SENSOR_THREAD_Initialize(void) 
{
 
    int16_t errorCode = MCP4XCXFX_SUCCESS;
        
    // provide the i2c config parameters
    deviceInit.interfaceInit.i2cInit.drvIndex = DRV_I2C_INDEX_0;
    deviceInit.interfaceInit.i2cInit.i2cAddress = MCP4XCXFX_CLIENT_ADDRESS;
    deviceInit.interfaceInit.i2cInit.setup.clockSpeed = APP_SENSOR_I2C_CLOCK_SPEED;
    //i2c driver functions
    deviceInit.interfaceInit.i2cInit.i2cOpen                = DRV_I2C_Open;
    deviceInit.interfaceInit.i2cInit.i2cWriteRead           = DRV_I2C_WriteReadTransferAdd;
    deviceInit.interfaceInit.i2cInit.i2cWrite               = DRV_I2C_WriteTransferAdd;
    deviceInit.interfaceInit.i2cInit.i2cTransferSetup       = DRV_I2C_TransferSetup;
    deviceInit.interfaceInit.i2cInit.i2cTransferStatusGet   = DRV_I2C_TransferStatusGet;
    deviceInit.interfaceInit.i2cInit.i2cTransferCallbackSet = DRV_I2C_TransferEventHandlerSet;
    //alternative test: there is no i2c event callback support (rely on transfer status polling)
    //deviceInit.i2c_init.i2cTransferCallbackSet = NULL;
    
    /*
    //provide the spi config parameters
    deviceInit.interfaceInit.spiInit.drvIndex = DRV_SPI_INDEX_0;
    deviceInit.interfaceInit.spiInit.setup.baudRateInHz     = APP_SENSOR_SPI_BAUDRATE;
    //SPI Mode (0,0)
    deviceInit.interfaceInit.spiInit.setup.clockPolarity    = DRV_SPI_CLOCK_POLARITY_IDLE_LOW;
    deviceInit.interfaceInit.spiInit.setup.clockPhase       = DRV_SPI_CLOCK_PHASE_VALID_LEADING_EDGE;
    
    deviceInit.interfaceInit.spiInit.setup.dataBits         = DRV_SPI_DATA_BITS_8;
   
    //deviceInit.interfaceInit.spiInit.setup.chipSelect       = SYS_PORT_PIN_PA18;
    //deviceInit.interfaceInit.spiInit.setup.csPolarity       = DRV_SPI_CS_POLARITY_ACTIVE_LOW;
    deviceInit.interfaceInit.spiInit.spiEnableCS            = enableCS_PA18;
    deviceInit.interfaceInit.spiInit.spiDisableCS           = disableCS_PA18;
     
    //spi driver functions
    deviceInit.interfaceInit.spiInit.spiOpen                = DRV_SPI_Open;
    deviceInit.interfaceInit.spiInit.spiWriteRead           = DRV_SPI_WriteReadTransferAdd;
    deviceInit.interfaceInit.spiInit.spiWrite               = DRV_SPI_WriteTransferAdd;
    deviceInit.interfaceInit.spiInit.spiRead                = DRV_SPI_WriteTransferAdd;
    deviceInit.interfaceInit.spiInit.spiTransferSetup       = DRV_SPI_TransferSetup;
    deviceInit.interfaceInit.spiInit.spiTransferStatusGet   = DRV_SPI_TransferStatusGet;
    deviceInit.interfaceInit.spiInit.spiTransferCallbackSet = DRV_SPI_TransferEventHandlerSet;
    //alternative test: there is no spi event callback support (rely on transfer status polling)
    //deviceInit.interfaceInit.spiInit.spiTransferCallbackSet = NULL;
     
     */
    

    // provide the library config parameters
    deviceInit.syncMode = true;    //use the sync mode
    deviceInit.deviceID = MCP47FEB14;

    printf("\nMCP4XCXFX_Device_Initialize(): ");
    errorCode = MCP4XCXFX_InitDevice(&deviceContext, deviceInit);
    if (errorCode != MCP4XCXFX_SUCCESS){
        printf("fail: %d", errorCode);
    }else{
        printf("done");
    }
}

/******************************************************************************
  Function:
    void APP_SENSOR_THREAD_Tasks ( void )

  Remarks:
    See prototype in app_sensor_thread.h.
 */

void APP_SENSOR_THREAD_Tasks(void) 
{

    if (MCP4XCXFX_Device_IsInitialized(&deviceContext) == false){
        printf("\nDevice init error. Stop.");
        while(1);
    }
}

            


/*******************************************************************************
 End of File
 */