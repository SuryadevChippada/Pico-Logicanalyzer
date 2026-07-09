/*
  (c) 2025 Microchip Technology Inc. and its subsidiaries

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
#include "app.h"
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
    This structure should be initialized by the APP_Initialize function.

    Application strings and buffers are be defined outside this structure.
*/

APP_DATA appData;

extern MCP4XCXFX_DEVICE_CONTEXT deviceContext;

MCP4XCXFX_device_ID deviceID;
uint16_t data[MCP4XCXFX_8ch];
uint16_t dataNV;
MCP4XCXFX_VREF_REGFIELDS vref_ctrl;
MCP4XCXFX_PWDN_REGFIELDS pwdn_ctrl;
MCP4XCXFX_GCST_REGFIELDS gain_ctrl;
MCP4XCXFX_GCAD_REGFIELDS gain_ctrl_add;
MCP4XCXFX_EVENT lastEvent = MCP4XCXFX_EVENT_NONE;
int16_t lastError = MCP4XCXFX_SUCCESS;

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

// *****************************************************************************
// *****************************************************************************
// Section: Application Initialization and State Machine Functions
// *****************************************************************************
// *****************************************************************************

/*******************************************************************************
  Function:
    void APP_Initialize ( void )

  Remarks:
    See prototype in app.h.
 */

void APP_Initialize ( void )
{
    /* Place the App state machine in its initial state. */
    appData.state = APP_STATE_INIT;
    
    appData.timerHandle = SYS_TIME_HANDLE_INVALID;
    appData.time_MS = WAIT_MS;
}


/******************************************************************************
  Function:
    void APP_Tasks ( void )

  Remarks:
    See prototype in app.h.
 */

void APP_Tasks ( void )
{
    int16_t errorCode = MCP4XCXFX_SUCCESS;
    /* Check the application's current state. */
    switch ( appData.state ){
        /* Application's initial state. */
        case APP_STATE_INIT:
        {
            if(MCP4XCXFX_Device_IsInitialized(&deviceContext) == true){
                appData.state = APP_STATE_READ_VREF_CTRL;    // go to next app state
            }
            break;
        }        
        
        //DATA FROM VOLATILE MEMORY       
        case APP_STATE_READ_VREF_CTRL:
        {
            printf("\n MCP4XCXFX_GetVrefCtrl: \n");
            errorCode = MCP4XCXFX_GetVrefCtrl(&deviceContext, &vref_ctrl);
            if (errorCode == MCP4XCXFX_SUCCESS){
                printf("VR0: %d \n", vref_ctrl.VR0);
                printf("VR1: %d \n", vref_ctrl.VR1);
                printf("VR2: %d \n", vref_ctrl.VR2);
                printf("VR3: %d \n", vref_ctrl.VR3);
                printf("VR4: %d \n", vref_ctrl.VR4);
                printf("VR5: %d \n", vref_ctrl.VR5);
                printf("VR6: %d \n", vref_ctrl.VR6);
                printf("VR7: %d \n", vref_ctrl.VR7);
                appData.state = APP_STATE_READ_PWDN_CTRL;  // go to next app state                
            }else{
                printf("fail: %d", errorCode);
                appData.state = APP_STATE_WAIT;
            } 
            break;  
        }
        
        case APP_STATE_READ_PWDN_CTRL:
        {
            printf("\n MCP4XCXFX_GetPwrDownCtrl: \n");
            errorCode = MCP4XCXFX_GetPwrDownCtrl(&deviceContext, &pwdn_ctrl);
            if (errorCode == MCP4XCXFX_SUCCESS){
                printf("PD0: %d \n", pwdn_ctrl.PD0);
                printf("PD1: %d \n", pwdn_ctrl.PD1);
                printf("PD2: %d \n", pwdn_ctrl.PD2);
                printf("PD3: %d \n", pwdn_ctrl.PD3);
                printf("PD4: %d \n", pwdn_ctrl.PD4);
                printf("PD5: %d \n", pwdn_ctrl.PD5);
                printf("PD6: %d \n", pwdn_ctrl.PD6);
                printf("PD7: %d \n", pwdn_ctrl.PD7);
                appData.state = APP_STATE_READ_GCST_CTRL;  // go to next app state                
            }else{
                printf("fail: %d", errorCode);
                appData.state = APP_STATE_WAIT;
            } 
            break;  
        }
        
        case APP_STATE_READ_GCST_CTRL:
        {
            printf("\n MCP4XCXFX_GetGainCtrl: \n");
            errorCode = MCP4XCXFX_GetGainCtrl(&deviceContext, &gain_ctrl);
            if (errorCode == MCP4XCXFX_SUCCESS){
                printf("G0: %d \n", gain_ctrl.G0);
                printf("G1: %d \n", gain_ctrl.G1);
                printf("G2: %d \n", gain_ctrl.G2);
                printf("G3: %d \n", gain_ctrl.G3);
                printf("G4: %d \n", gain_ctrl.G4);
                printf("G5: %d \n", gain_ctrl.G5);
                printf("G6: %d \n", gain_ctrl.G6);
                printf("G7: %d \n", gain_ctrl.G7);
                printf("POR: %d \n", gain_ctrl.POR);
                printf("NV: %d \n", gain_ctrl.NV);
                appData.state = APP_STATE_READ_CHn_WIPER;  // go to next app state                
            }else{
                printf("fail: %d", errorCode);
                appData.state = APP_STATE_WAIT;
            } 
            break; 
        }
        
        case APP_STATE_READ_CHn_WIPER:
        {
            uint8_t channelNo = MCP4XCXFX_ch0;
            bool errorDect = false;
            for (channelNo = MCP4XCXFX_ch0; channelNo < deviceContext.channels; channelNo++){
                data[channelNo] = 0;
                printf("\n MCP4XCXFX_GetWiper(ch%d): ", channelNo);
                errorCode = MCP4XCXFX_GetWiper(&deviceContext, &data[channelNo], channelNo);
                if (errorCode == MCP4XCXFX_SUCCESS){
                    printf("%d", data[channelNo]);
                }else{
                    printf("fail: %d", errorCode);
                    errorDect = true;
                }
            }
            if (errorDect == false){
                appData.state = APP_STATE_WRITE_CHn_WIPER;
            }else{
                appData.state = APP_STATE_WAIT;
            } 
            break;
        }
        
        case APP_STATE_WRITE_CHn_WIPER:
        {
            uint8_t channelNo = MCP4XCXFX_ch0;
            for (channelNo = MCP4XCXFX_ch0; channelNo < deviceContext.channels; channelNo++){
                printf("\n MCP4XCXFX_SetWiper(ch%d): ", channelNo);
                errorCode = MCP4XCXFX_SetWiper(&deviceContext, (data[channelNo] ^ 0x3F), channelNo);
                if (errorCode == MCP4XCXFX_SUCCESS){
                    printf("%d", (data[channelNo] ^ 0x3F));
                }else{
                    printf("fail: %d", errorCode);
                }
            }
            if (errorCode == MCP4XCXFX_SUCCESS){
                appData.state = APP_STATE_WAIT;
            }else{
                appData.state = APP_STATE_WAIT;
            } 
            break;
        }
                
        //DATA FROM NON-VOLATILE MEMORY                
        case APP_STATE_READ_VREF_CTRL_NV:
        {
            printf("\n MCP4XCXFX_GetVrefCtrl_NV: \n");
            errorCode = MCP4XCXFX_GetVrefCtrl_NV(&deviceContext, &vref_ctrl);
            if (errorCode == MCP4XCXFX_SUCCESS){
                printf("VR0: %d \n", vref_ctrl.VR0);
                printf("VR1: %d \n", vref_ctrl.VR1);
                printf("VR2: %d \n", vref_ctrl.VR2);
                printf("VR3: %d \n", vref_ctrl.VR3);
                printf("VR4: %d \n", vref_ctrl.VR4);
                printf("VR5: %d \n", vref_ctrl.VR5);
                printf("VR6: %d \n", vref_ctrl.VR6);
                printf("VR7: %d \n", vref_ctrl.VR7);
                appData.state = APP_STATE_READ_PWDN_CTRL_NV;  // go to next app state                
            }else{
                printf("fail: %d", errorCode);
                appData.state = APP_STATE_WAIT;
            } 
            break;  
        }
        
        case APP_STATE_READ_PWDN_CTRL_NV:
        {
            printf("\n MCP4XCXFX_GetPwrDownCtrl_NV: \n");
            errorCode = MCP4XCXFX_GetPwrDownCtrl_NV(&deviceContext, &pwdn_ctrl);
            if (errorCode == MCP4XCXFX_SUCCESS){
                printf("PD0: %d \n", pwdn_ctrl.PD0);
                printf("PD1: %d \n", pwdn_ctrl.PD1);
                printf("PD2: %d \n", pwdn_ctrl.PD2);
                printf("PD3: %d \n", pwdn_ctrl.PD3);
                printf("PD4: %d \n", pwdn_ctrl.PD4);
                printf("PD5: %d \n", pwdn_ctrl.PD5);
                printf("PD6: %d \n", pwdn_ctrl.PD6);
                printf("PD7: %d \n", pwdn_ctrl.PD7);
                appData.state = APP_STATE_READ_GCAD_CTRL_NV;  // go to next app state                
            }else{
                printf("fail: %d", errorCode);
                appData.state = APP_STATE_WAIT;
            } 
            break;  
        }
        
        case APP_STATE_READ_GCAD_CTRL_NV:
        {
            printf("\n MCP4XCXFX_GetGainCtrl_NV: \n");
            errorCode = MCP4XCXFX_GetGainCtrl_NV(&deviceContext, &gain_ctrl_add);
            if (errorCode == MCP4XCXFX_SUCCESS){
                printf("G0: %d \n", gain_ctrl_add.G0);
                printf("G1: %d \n", gain_ctrl_add.G1);
                printf("G2: %d \n", gain_ctrl_add.G2);
                printf("G3: %d \n", gain_ctrl_add.G3);
                printf("G4: %d \n", gain_ctrl_add.G4);
                printf("G5: %d \n", gain_ctrl_add.G5);
                printf("G6: %d \n", gain_ctrl_add.G6);
                printf("G7: %d \n", gain_ctrl_add.G7);
                printf("ADLCK: %d \n", gain_ctrl_add.ADLCK);
                printf("ADDR_I2C: %d \n", gain_ctrl_add.ADDR_I2C);
                appData.state = APP_STATE_READ_CHn_WIPER_NV;  // go to next app state                
            }else{
                printf("fail: %d", errorCode);
                appData.state = APP_STATE_WAIT;
            } 
            break; 
        }
        
        case APP_STATE_READ_CHn_WIPER_NV:
        {
            uint8_t channelNo = MCP4XCXFX_ch0;
            bool errorDect = false;
            for (channelNo = MCP4XCXFX_ch0; channelNo < deviceContext.channels; channelNo++){
                printf("\n MCP4XCXFX_GetWiperNV(ch%d): ", channelNo);
                errorCode = MCP4XCXFX_GetWiper_NV(&deviceContext, &dataNV, channelNo);
                if (errorCode == MCP4XCXFX_SUCCESS){
                    printf("%d", dataNV);
                }else{
                    printf("fail: %d", errorCode);
                    errorDect = true;
                }
            }
            if (errorDect == false){
                appData.state = APP_STATE_WAIT;
            }else{
                appData.state = APP_STATE_WAIT;
            } 
            break;
        }
                
        //WAIT
        case APP_STATE_WAIT:{
            if(appData.timerHandle == SYS_TIME_HANDLE_INVALID){
                //create a non-blocking one-shot timer
                if (SYS_TIME_DelayMS(appData.time_MS, &appData.timerHandle) != SYS_TIME_SUCCESS){
                    printf("\nTimer error -> skip waiting");
                    appData.state = APP_STATE_READ_CHn_WIPER;  //go to next app state                        
                }else{
                    printf("\nWait %ld ms:", appData.time_MS);
                } 
            }else{
                //check the timer expiration
                if (SYS_TIME_DelayIsComplete(appData.timerHandle) == true){
                    printf("done");
                    appData.timerHandle = SYS_TIME_HANDLE_INVALID;                    
                    appData.state = APP_STATE_READ_CHn_WIPER;  //go to next app state
                }         
            }
            break;
        }
            
        /* The default state should never be executed. */
        default:
        {
            printf("\nRestart App");
            appData.state = APP_STATE_INIT; //start over            
            break;
        }
    }
    
    /* other application tasks */
    //was the device busy?
    if( errorCode == MCP4XCXFX_BUSY ) printf(" device busy!");
    
    //device last event check
    errorCode = MCP4XCXFX_GetEventStatus(&deviceContext, &lastEvent, &lastError);
    if(errorCode != MCP4XCXFX_SUCCESS){
        printf("\n\nMCP4XCXFX_GetEventStatus() fail");
    }else{
        if(lastEvent == MCP4XCXFX_EVENT_REQUEST_FAIL){
            printf("\n\nLast event: %d, Last error %d", lastEvent, lastError);
        }
    }    

}


/*******************************************************************************
 End of File
 */
