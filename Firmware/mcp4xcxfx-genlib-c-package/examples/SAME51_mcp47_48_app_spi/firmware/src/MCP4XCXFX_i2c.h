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
#ifndef MCP4XCXFX_I2C_H
#define MCP4XCXFX_I2C_H

#ifdef  __cplusplus
extern "C" {
#endif /* __cplusplus */
    
/** @file MCP4XCXFX_i2c.h
 * This file implements the device communication functions over i2c interface
 * and the associated data types and data structures.
 * The I2C support functions are platform and OS dependent. 
 * @attention Platform specific files must be included for using the I2C support.
 *
 * MCP4XCXFX library defines here a "generic" I2C API:
 * - MCP4XCXFX_I2C_Initialize()              - Setup the I2C communication with the MCP4XCXFX device
 * - MCP4XCXFX_I2C_TransferSetup()           - Change the I2C transfer attributes 
 * - MCP4XCXFX_I2C_WriteRead()               - Write + Read data transfer with the device
 * - MCP4XCXFX_I2C_Write()                   - Write data to the device
 * - MCP4XCXFX_I2C_TransferStatusGet()       - Report the data transfer status
 * - MCP4XCXFX_I2C_TransferEventHandlerSet() - Register the I2C transfer event callback function
 */    
    
/*
 *   Section: Included Files
 */
#include <stdint.h>
#include <stdbool.h>
#include "driver/driver.h"
#include "system/system.h"
// Platform specific I2C driver support     
// include the necessary driver header file 
//#include "driver/i2c/drv_i2c.h"
// or define the following data types and constants in target platform adaptation:

/*
 * Target platform adaptation data types and services
 */    

/** DRV_I2C_HANDLE identifier is associated to a driver instance, which was open by a driver client. 
 * This is used internally by the MCP4XCXFX library (no need for the user application to handle it.)
 * @attention This type is platform specific and may not be implemented by some i2c drivers. 
 */
/* Placeholder definition, if no I2C driver included */
typedef uintptr_t DRV_I2C_HANDLE;
//typedef DRV_HANDLE DRV_I2C_HANDLE;

/** DRV_I2C_TRANSFER_HANDLE identifier is assigned by the i2c driver 
 * to a pending i2c transfer. This is used internally by the MCP4XCXFX library 
 * (no need for the user application to handle it).
 * @attention This type is platform specific and may not be implemented by some i2c drivers.
 */
/* Placeholder definition, if no I2C driver included */
typedef uintptr_t DRV_I2C_TRANSFER_HANDLE;

/** MCP4XCXFX_I2C_TRANSFER_SETUP structure is the input parameter for the function
 * MCP4XCXFX_I2C_TransferSetup(). It usually contains the i2c clock rate configuration parameter. 
 * MCP4XCXFX library configures the I2C transfer parameters at the library initialization 
 * but the user application may call MCP4XCXFX_I2C_TransferSetup() function anytime to change them.
 * @attention This type is platform specific and may differ among different i2c drivers.
 */
/* Placeholder definition, if no I2C driver included */
typedef struct
{
    /* clock speed */
    uint32_t clockSpeed;
} DRV_I2C_TRANSFER_SETUP;  

/** pi2c_init->i2cOpen() may return MCP4XCXFX_I2C_HANDLE_INVALID in case of failure.
 * @attention The define must be updated according to the platform I2C API. */
/* Placeholder definition, if no I2C driver included */
#define DRV_I2C_HANDLE_INVALID  ((DRV_I2C_HANDLE)(-1))
//#define DRV_I2C_HANDLE_INVALID          DRV_HANDLE_INVALID

/** pi2c_context->i2cWriteRead() and pi2c_context->i2cWrite() may return 
 * MCP4XCXFX_I2C_TRANSFER_HANDLE_INVALID in case of failure.
 * @attention The define must be updated according to the platform I2C API. */
/* Placeholder definition, if no I2C driver included */
#define DRV_I2C_TRANSFER_HANDLE_INVALID  ((DRV_I2C_TRANSFER_HANDLE)(-1))
//#define MCP4XCXFX_I2C_TRANSFER_HANDLE_INVALID DRV_I2C_TRANSFER_HANDLE_INVALID

/** MCP4XCXFX_I2C_TRANSFER_EVENT enum type defines the i2c event identifiers returned 
 * by the i2c transfer functions or reported to the I2C transfer callback function 
 * (if supported by the driver).
 */
/* Placeholder definition, if no I2C driver included */
typedef enum
{
    /* Transfer request is pending */
    DRV_I2C_TRANSFER_EVENT_PENDING = 0,
    /* All data from or to the buffer was transferred successfully. */
    DRV_I2C_TRANSFER_EVENT_COMPLETE = 1,
    /* Transfer Handle given is expired. It means transfer
    is completed but with or without error is not known. */
    DRV_I2C_TRANSFER_EVENT_HANDLE_EXPIRED = 2,
    /* There was an error while processing the buffer transfer request. */
    DRV_I2C_TRANSFER_EVENT_ERROR = -1,
    DRV_I2C_TRANSFER_EVENT_HANDLE_INVALID = -2
} DRV_I2C_TRANSFER_EVENT;
typedef enum
{
    /** Transfer request is pending */
    MCP4XCXFX_I2C_TRANSFER_EVENT_PENDING = DRV_I2C_TRANSFER_EVENT_PENDING,
    /** All data from or to the buffer was transferred successfully. */
    MCP4XCXFX_I2C_TRANSFER_EVENT_COMPLETE = DRV_I2C_TRANSFER_EVENT_COMPLETE,
    /** Transfer Handle given is expired. It means transfer
        is completed but with or without error is not known. */            
    MCP4XCXFX_I2C_TRANSFER_EVENT_HANDLE_EXPIRED = DRV_I2C_TRANSFER_EVENT_HANDLE_EXPIRED, 
    /** There was an error while processing the buffer transfer request. */
    MCP4XCXFX_I2C_TRANSFER_EVENT_ERROR = DRV_I2C_TRANSFER_EVENT_ERROR,
    MCP4XCXFX_I2C_TRANSFER_EVENT_HANDLE_INVALID = DRV_I2C_TRANSFER_EVENT_HANDLE_INVALID,
    /* additional event codes */
    MCP4XCXFX_I2C_TRANSFER_NO_EVENT = 100
} MCP4XCXFX_I2C_TRANSFER_EVENT, *MCP4XCXFX_I2C_TRANSFER_EVENT_P;


/** 
 * @brief I2C event callback function type.
 * 
 * The I2C event handler function is implemented by the MCP4XCXFX device library and is  
 * called by the I2C communication adaptation layer if the platform I2C driver 
 * supports the registration of callback event handlers.
 * The library event handler function is registered to the I2C adaptation layer by the 
 * call of the MCP4XCXFX_I2C_TransferEventHandlerSet() function.
 * Note: If the platform I2C driver has no callback support, the library checks the 
 * status of the I2C communication using MCP4XCXFX_I2C_TransferStatusGet() then calls the event handler.
 * @param event [in] - MCP4XCXFX_I2C_TRANSFER_EVENT type
 * @param context [in] - uintptr_t type pointer to the object registered by the library, 
 *                       returned back to the library by the event handler call.
 */
typedef void ( *MCP4XCXFX_I2C_TRANSFER_EVENT_HANDLER_P )( MCP4XCXFX_I2C_TRANSFER_EVENT event, uintptr_t context );

/* Placeholder definition, if no I2C driver included */
typedef void (*DRV_I2C_TRANSFER_EVENT_HANDLER )( 
                DRV_I2C_TRANSFER_EVENT event, 
                DRV_I2C_TRANSFER_HANDLE transferHandle, 
                uintptr_t context );

/* Placeholder definition, if no I2C driver included */
//typedef enum
//{
//    DRV_IO_INTENT_READ               = 1 << 0, /* Read */
//    DRV_IO_INTENT_WRITE              = 1 << 1, /* Write */
//    DRV_IO_INTENT_READWRITE          = DRV_IO_INTENT_READ|DRV_IO_INTENT_WRITE,   /* Read and Write*/
//    /* The driver will block and will return when the operation is complete */
//    DRV_IO_INTENT_BLOCKING           = 0 << 2,
//    /* The driver will return immediately */
//    DRV_IO_INTENT_NONBLOCKING        = 1 << 2,
//    /* The driver will support only one client at a time */
//    DRV_IO_INTENT_EXCLUSIVE          = 1 << 3,
//    /* The driver will support multiple clients at a time */
//    DRV_IO_INTENT_SHARED             = 0 << 3
//} DRV_IO_INTENT;

/** 
 * @brief Pointer type to the I2C Open function.
 * 
 * The I2C Open function is implemented on some platforms by the I2C drivers   
 * and must be called to initiate the I2C communication.
 * The parameter list and the parameters types are platform specific.
 * As an example, the parameter list may contain an I2C bus index and the access attributes. 
 * The function usually returns a handle which must be provided as parameter to other I2C functions.
 * 
 * @attention The typedef must be updated according to the platform I2C API
 */
typedef DRV_I2C_HANDLE (*DRV_I2C_Open_P)(const SYS_MODULE_INDEX, const DRV_IO_INTENT);

/** 
 * @brief Pointer type to the I2C WriteRead transfer function.
 * 
 * The I2C WriteRead function starts an I2C write sequence followed by an I2C read sequence. 
 * The function execution is platform specific, 
 * it may return after the I2c transfer is completed or immediately.
 * 
 * @attention The typedef must be updated according to the platform I2C API
 */
typedef void (*DRV_I2C_WriteReadTransferAdd_P)(
        const DRV_I2C_HANDLE,
        const uint16_t, 
        void* const, 
        const size_t, 
        void* const, 
        const size_t, 
        DRV_I2C_TRANSFER_HANDLE* const);

/** 
 * @brief Pointer type to the I2C Write transfer function.
 * 
 * The I2C Write function starts an I2C write sequence. 
 * The function execution is platform specific, 
 * it may return after the I2c transfer is completed or immediately.
 * 
 * @attention The typedef must be updated according to the platform I2C API
 */
typedef void (*DRV_I2C_WriteTransferAdd_P)(
        const DRV_I2C_HANDLE,
        const uint16_t,
        void* const,
        const size_t,
        DRV_I2C_TRANSFER_HANDLE* const
);

/** 
 * @brief Pointer type to the I2C transfer parameters setup function.
 * 
 * The function implementation is platform specific. 
 * For example, it may let the caller change the transfer baudrate (I2C clock frequency).
 * 
 * @attention The typedef must be updated according to the platform I2C API
 */
typedef bool (*DRV_I2C_TransferSetup_P)( const DRV_I2C_HANDLE , DRV_I2C_TRANSFER_SETUP*);

/** 
 * @brief Pointer type to the I2C transfer status query function.
 * 
 * The function implementation is platform specific. 
 * For example, it may return the last I2C event type.
 * 
 * @attention The typedef must be updated according to the platform I2C API
 */
typedef DRV_I2C_TRANSFER_EVENT (* DRV_I2C_TransferStatusGet_P)(const DRV_I2C_TRANSFER_HANDLE);

/** 
 * @brief Pointer type to the I2C transfer event callback registration function.
 * 
 * The function implementation is platform specific. 
 * For example, it may require as parameter the "I2C handle" returned by the "open" function.
 * 
 * @remark Some platforms may not implement support for I2C event callback, hence
 * they will have no callback registration function. This implies that the I2C communication 
 * is synchronous (the communication functions return when the communication 
 * is completed or in case of error). The MCP4XCXFX library can handle this scenario also.
 * 
 * @attention The typedef must be updated according to the platform I2C API
 */
typedef void (*DRV_I2C_TransferEventHandlerSet_P)(
                const DRV_I2C_HANDLE,
                const DRV_I2C_TRANSFER_EVENT_HANDLER,
                const uintptr_t);

/** @struct _MCP4XCXFX_I2C_INIT 
 * @brief _MCP4XCXFX_I2C_INIT structure type parameter for the MCP4XCXFX_I2C_Initialize() function.
 * 
 * The structure must contain the initialization values for various I2C attributes and members 
 * of the _MCP4XCXFX_I2C_CONTEXT structure.
 * - i2cAddress:
 *      + I2C 7-bit device address 
 * - drvIndex:
 *      + I2C bus index. On some platforms it indicates which I2C bus/controller
 *        must be initialized and "open" for communication 
 *        (MCP4XCXFX_I2C_Initialize() calls the driver "open" function). 
 *        On other platforms it may not exist.
 *      + *This property is platform specific.*
 * - setup:
 *      + I2C communication parameters. On some platforms this is a structure 
 *        containing the i2c baude-rate setting.
 *      + *This property is platform specific.*
 * - i2cOpen:
 *      + Pointer to the i2c driver "open" function. 
 *        The "Open" function is called by the MCP4XCXFX_I2C_Initialize().
 *      + It must be set to NULL if the platform i2c driver does not implement the "Open" function. 
 *      + *This property is platform specific.*
 * - i2cWriteRead:
 *      + Pointer to the i2c driver "WriteRead" function. 
 *      + The platform i2c "WriteRead" function must be supported. 
 *        It typically implements the i2c "read" operations.
 *      + *This property is platform specific.*
 * - i2cWrite:
 *      + Pointer to the i2c driver "Read" function. 
 *      + The platform i2c "Write" function must be supported.
 *        It typically implements the  i2c "write" operations.
 *      + *This property is platform specific.*
 * - i2cTransferSetup:
 *      + Pointer to the i2c driver "TransferSetup" function. 
 *      + The platform i2c "i2cTransferSetup" function may not be supported.
 *        It must be set to NULL if the platform i2c driver does not implement 
 *        the "TransferSetup" function.
 *      + *This property is platform specific.*
 * - i2cTransferStatusGet:
 *      + Pointer to the i2c transfer "StatusGet" function. 
 *      + If "StatusGet" function is not supported by the i2c driver, 
 *        then it must support the event handler callback and the callback registration function. 
 *      + *This property is platform specific.*
 * - i2cTransferCallbackSet:
 *      + Pointer to the i2c transfer event "callback registration" function. 
 *      + If the "callback registration" function is not supported by the i2c driver, 
 *        then it must support the i2c "transfer status query" function. 
 *      + *This property is platform specific.*
 */
typedef struct _MCP4XCXFX_I2C_INIT{
    uint16_t                            i2cAddress;             /**< I2C 7-bit device address  */
    SYS_MODULE_INDEX                    drvIndex;               /**< I2C bus index. 
                                                                     @attention This property is platform specific. */
    DRV_I2C_TRANSFER_SETUP              setup;                  /**< I2C communication parameters. 
                                                                     @attention This property is platform specific. */
    //pointers to i2c driver functions
    DRV_I2C_Open_P                      i2cOpen;                /**< Pointer to the i2c "Open" function, or NULL 
                                                                    @attention This property is platform specific. */
    DRV_I2C_WriteReadTransferAdd_P      i2cWriteRead;           /**< Pointer to the i2c "WriteRead" function 
                                                                    @attention This property is platform specific. */
    DRV_I2C_WriteTransferAdd_P          i2cWrite;               /**< Pointer to the i2c "Write" function 
                                                                    @attention This property is platform specific. */
    DRV_I2C_TransferSetup_P             i2cTransferSetup;       /**< Pointer to the i2c "TransferSetup" function, or NULL 
                                                                    @attention This property is platform specific. */
    DRV_I2C_TransferStatusGet_P         i2cTransferStatusGet;   /**< Pointer to the i2c "StatusGet" function, or NULL 
                                                                    @attention This property is platform specific. */
    DRV_I2C_TransferEventHandlerSet_P i2cTransferCallbackSet;   /**< Pointer to the i2c transfer event callback "registration" function, or NULL 
                                                                    @attention This property is platform specific. */
}MCP4XCXFX_I2C_INIT, *MCP4XCXFX_I2C_INIT_P;

/** @struct _MCP4XCXFX_I2C_CONTEXT
 * @brief _MCP4XCXFX_I2C_CONTEXT structure type holds the I2C related attributes for one MCP4XCXFX device
 * 
 * The structure is initialized by the MCP4XCXFX_I2C_Initialize() function using the configuration
 * values provisioned with MCP4XCXFX_I2C_INIT parameter.
 * - i2cAddress:
 *      + I2C 7-bit device address 
 * - pi2cEventHandler:
 *      + the pointer to the MCP4XCXFX library callback function for the i2c transfer events,
 *        called by MCP4XCXFX_I2CDRV_EventHandler().
 *      + If the I2C driver does not support the events callback, 
 *        the events are polled and handled by the library directly. 
 * - pi2cEventHandlerContext:
 *      + the pointer to the object registered by the MCP4XCXFX_I2C_TransferEventHandlerSet() call, 
 *        which is returned back to the library by the event handler callback.
 * - i2cEventCallbackRegistered:
 *      + true if a callback function was registered (pi2cEventHandler not NULL) for the i2c transfer events,
 *        false otherwise.
 * - i2cHandle:
 *      + The handle returned by the "Open" function, if implemented by the i2c driver.
 *      + *This property is platform specific.*
 * - i2cTransferHandle:
 *      + The handle returned by the calls to the i2c driver transfer functions"WriteRead" and "Write". 
 *      + *This property is platform specific.*
 * - i2cWriteRead: 
 *      + Pointer to the i2c driver "WriteRead" function.
 *      + The platform i2c "WriteRead" function must be supported. It typically implements the i2c "read" operations.
 *      + *This property is platform dependent.*
 * - i2cWrite:
 *      + Pointer to the i2c driver "Write" function. 
 *      + The platform i2c "Write" function must be supported.It typically implements the  i2c "write" operations.
 *      + *This property is platform dependent.* 
 * - i2cTransferSetup:
 *      + Pointer to the i2c driver "TransferSetup" function. 
 *      + The platform i2c "i2cTransferSetup" function may not be supported. 
 *        It must be set to NULL if the platform i2c driver does not implement the "TransferSetup" function.
 *      + *This property is platform dependent.*
 * - i2cTransferStatusGet:
 *      + Pointer to the i2c transfer "StatusGet" function. 
 *      + If "StatusGet" function is not supported by the i2c driver, 
 *        then it must support the event handler callback and the callback registration function. 
 *      + *This property is platform dependent.*
 * - i2cTransferCallbackSet:
 *      + Pointer to the i2c transfer event "callback registration" function. 
 *      + If the "callback registration" function is not supported by the i2c driver, 
 *        then it must support the i2c "transfer status query" function. 
 *      + *This property is platform dependent.*
 */
typedef struct _MCP4XCXFX_I2C_CONTEXT{
    uint16_t                                i2cAddress;                 /**< I2C 7-bit device address  */
    MCP4XCXFX_I2C_TRANSFER_EVENT_HANDLER_P  pi2cEventHandler;           /**< Callback function for the I2C transfer events */
    uintptr_t                               pi2cEventHandlerContext;    /**< Context object returned to the callback function */
    bool                                    i2cEventCallbackRegistered; /**< Indication that callback function is registered */
    //i2c driver dependent handles
    DRV_I2C_HANDLE                          i2cHandle;                  /**< The handle returned by the "Open" function 
                                                                            @attention This property is platform specific. */
    DRV_I2C_TRANSFER_HANDLE                 i2cTransferHandle;          /**< I2C transfer handle returned by "WriteRead" and "Write" functions
                                                                            @attention This property is platform specific. */
    //pointers to i2c driver functions
    DRV_I2C_WriteReadTransferAdd_P          i2cWriteRead;               /**< Pointer to the i2c "WriteRead" function 
                                                                            @attention This property is platform specific. */
    DRV_I2C_WriteTransferAdd_P              i2cWrite;                   /**< Pointer to the i2c "Write" function 
                                                                            @attention This property is platform specific. */
    DRV_I2C_TransferSetup_P                 i2cTransferSetup;           /**< Pointer to the i2c "TransferSetup" function, or NULL 
                                                                            @attention This property is platform specific. */
    DRV_I2C_TransferStatusGet_P             i2cTransferStatusGet;       /**< Pointer to the i2c "StatusGet" function, or NULL 
                                                                            @attention This property is platform specific. */
    DRV_I2C_TransferEventHandlerSet_P       i2cTransferCallbackSet;     /**< Pointer to the i2c transfer event callback "registration" function, or NULL 
                                                                            @attention This property is platform specific. */
}MCP4XCXFX_I2C_CONTEXT, *MCP4XCXFX_I2C_CONTEXT_P;


/*
 * Target platform adaptation functions 
 */

/** 
 * @brief Change the I2C transfer attributes
 * 
 * This is a platform specific function. The function calls the I2C driver specific function
 * which makes it possible to change the I2C communication parameters (e.g. the baudrate).
 * The function is called by the MCP4XCXFX_I2C_Initialize() function but can be also called 
 * by the user application anytime after the MCP4XCXFX library initialization - MCP4XCXFX_Device_Initialize()   
 * @param i2c_context [in] - MCP4XCXFX_I2C_CONTEXT structure holding the I2C attributes related to one I2C device 
 * @param setup [in] - MCP4XCXFX_I2C_TRANSFER_SETUP structure holding the new values for certain i2c attributes
 * @return 
 *  - *true* - if the function call is successful
 *  - *false* - if the driver setup function fails or if the platform driver dos not support it. 
 */
inline bool MCP4XCXFX_I2C_TransferSetup( const MCP4XCXFX_I2C_CONTEXT i2c_context, DRV_I2C_TRANSFER_SETUP *setup ){
    if(i2c_context.i2cTransferSetup != NULL){
        return i2c_context.i2cTransferSetup(i2c_context.i2cHandle, setup);
    }else{
        return false;
    }
}

/**
 * @brief Setup the I2C communication with the MCP4XCXFX device
 * 
 * The function performs the initialization of the device I2C interface attributes
 * saves in the device's i2c context structure the pointers to the I2C driver functions 
 * which are used by the I2C platform adaptation layer and calls the i2c driver "Open" 
 * and "TransferSetup" function if they are supported by the i2c driver.
 * The function implementation is platform specific.
 * The function is called by the MCP4XCXFX library initialization - MCP4XCXFX_Device_Initialize()
 * @param pi2c_context [out] - pointer to the MCP4XCXFX_I2C_CONTEXT structure allocated for the MCP4XCXFX device
 * @param i2c_init [in] - MCP4XCXFX_I2C_INIT structure, provisioned by the user application 
 *                        with the necessary initialization values.
 * @return 
 *  - *true* - if the function call is completed successfully
 *  - *false* - if the pi2c_context is NULL
 *  - *false* - if i2c_init.i2cWriteRead or i2c_init.i2cWrite are NULL
 *  - *false* - if i2c_init.i2cTransferStatusGet and i2c_init.i2cTransferCallbackSet are both NULL 
 *  - *false* - in case of failed calls to other i2c driver specific functions (e.g. "Open" and "TransferSetup") 
 */
static inline bool MCP4XCXFX_I2C_Initialize( MCP4XCXFX_I2C_CONTEXT_P pi2c_context, MCP4XCXFX_I2C_INIT i2c_init){
    if( (pi2c_context == NULL) ||
        (i2c_init.i2cWriteRead == NULL) ||
        (i2c_init.i2cWrite == NULL) ) return false;
    
    // the i2c driver must support at least one of the i2c transfer event status query or event callback functions
    if( (i2c_init.i2cTransferStatusGet == NULL) && (i2c_init.i2cTransferCallbackSet == NULL) ) return false;
    
    // create a new i2cHandle
    if(i2c_init.i2cOpen != NULL){
        pi2c_context->i2cHandle = i2c_init.i2cOpen(i2c_init.drvIndex, DRV_IO_INTENT_READWRITE);
    }else{
        pi2c_context->i2cHandle = 0;
    }
    if(pi2c_context->i2cHandle == DRV_I2C_HANDLE_INVALID){
        return false;
    }
    // or get it from the initialization parameters
    // pi2c_context->i2cHandle = i2c_init.i2cHandle;

    pi2c_context->i2cAddress = i2c_init.i2cAddress;

    // set the pointers to i2c driver functions
    pi2c_context->i2cWriteRead           = i2c_init.i2cWriteRead;
    pi2c_context->i2cWrite               = i2c_init.i2cWrite;
    pi2c_context->i2cTransferSetup       = i2c_init.i2cTransferSetup;
    pi2c_context->i2cTransferStatusGet   = i2c_init.i2cTransferStatusGet;
    pi2c_context->i2cTransferCallbackSet = i2c_init.i2cTransferCallbackSet;
    
    pi2c_context->i2cEventCallbackRegistered = false;
    
    if( false == MCP4XCXFX_I2C_TransferSetup(*pi2c_context, &i2c_init.setup) ){
        return false;
    }
    return true;
}

/**
 * @brief Report the data transfer status
 * 
 * The function implementation is platform specific.
 * The i2c driver must support a transfer status query method in case that 
 * an i2c transfer event callback function is not supported. 
 * The MCP4XCXFX library uses this function to determine the status of the last i2c transfer
 * in case that i2c event callback is not supported.
 * @param i2c_context [in] - pointer to the MCP4XCXFX_I2C_CONTEXT structure allocated for the MCP4XCXFX device
 * @return 
 *  - event ID's as defined by *MCP4XCXFX_I2C_TRANSFER_EVENT* enum
 *  - *MCP4XCXFX_I2C_TRANSFER_NO_EVENT* - if the i2c_context.i2cTransferStatusGet is NULL
 */
inline MCP4XCXFX_I2C_TRANSFER_EVENT MCP4XCXFX_I2C_TransferStatusGet(MCP4XCXFX_I2C_CONTEXT i2c_context){
    if (i2c_context.i2cTransferStatusGet != NULL){
        return i2c_context.i2cTransferStatusGet(i2c_context.i2cTransferHandle);
    }else{
        return MCP4XCXFX_I2C_TRANSFER_NO_EVENT;
    }
}

/**
 * @brief Write + Read data transfer with the device.
 * 
 * The function starts an I2C write followed by an I2C read. 
 * The function implementation is platform specific. The function may return 
 * after the I2C transfer is completed or it may only initiate the transfer and 
 * return immediately. In case of error, the function returns immediately.
 * The MCP4XCXFX library can determine the completion of the I2C transfer either by
 * registering an I2C event callback (if supported by the i2c driver, 
 * using MCP4XCXFX_I2C_TransferEventHandlerSet() ) or by using 
 * MCP4XCXFX_I2C_TransferStatusGet() to poll the i2c status.
 * @param pi2c_context [in, out] - pointer to the MCP4XCXFX_I2C_CONTEXT structure allocated for the MCP4XCXFX device
 * @param writeBuffer [in] - buffer containing the data to be written to MCP4XCXFX device (e.g. the register address)
 * @param writeSize [in] - write data length (bytes)
 * @param readBuffer [out] - buffer containing the data read from the MCP4XCXFX device
 * @param readSize [in] - read data length (bytes)
 * @return 
 *  - *true* - if the I2C transfer was completed or if it was started successfully.
 *  - *false* - if the I2C transfer failed
 */
static inline bool MCP4XCXFX_I2C_WriteRead (
    MCP4XCXFX_I2C_CONTEXT_P pi2c_context,
    void* const writeBuffer,
    const size_t writeSize,
    void* const readBuffer,
    const size_t readSize)
{
    bool retcode = true;
    pi2c_context->i2cTransferHandle = DRV_I2C_TRANSFER_HANDLE_INVALID;
    (pi2c_context->i2cWriteRead)(pi2c_context->i2cHandle, 
                                 pi2c_context->i2cAddress, 
                                 writeBuffer, writeSize, 
                                 readBuffer, readSize, 
                                 &(pi2c_context->i2cTransferHandle));    
    if(pi2c_context->i2cTransferHandle == DRV_I2C_TRANSFER_HANDLE_INVALID){
        retcode = false;
    }
    return retcode;
};

/**
 * @brief Write data to the device.
 * 
 * The function starts an I2C write transfer. 
 * The function implementation is platform specific. The function may return 
 * after the I2C transfer is completed or it may only initiate the transfer and 
 * return immediately. In case of error, the function returns immediately.
 * The MCP4XCXFX library can determine the completion of the I2C transfer either by
 * registering an I2C event callback (if supported by the i2c driver, 
 * using MCP4XCXFX_I2C_TransferEventHandlerSet() ) or by using 
 * MCP4XCXFX_I2C_TransferStatusGet() to poll the i2c status.
 * @param pi2c_context [in, out] - pointer to the MCP4XCXFX_I2C_CONTEXT structure allocated for the MCP4XCXFX device
 * @param writeBuffer [in] - buffer containing the data to be written to MCP4XCXFX device
 * @param writeSize [in] - write data length (bytes)
 * @return 
 *  - *true* - if the I2C transfer was completed or if it was started successfully.
 *  - *false* - if the I2C transfer failed
 */
static inline bool MCP4XCXFX_I2C_Write(
    MCP4XCXFX_I2C_CONTEXT_P pi2c_context,
    void* const writeBuffer,
    const size_t writeSize)
{
    bool retcode = true;
    pi2c_context->i2cTransferHandle = DRV_I2C_TRANSFER_HANDLE_INVALID;
    pi2c_context->i2cWrite(pi2c_context->i2cHandle, pi2c_context->i2cAddress, 
                           writeBuffer, writeSize, &(pi2c_context->i2cTransferHandle));
    if(pi2c_context->i2cTransferHandle == DRV_I2C_TRANSFER_HANDLE_INVALID){
        retcode = false;
    }
    return retcode;
}

/**
 * @brief I2C driver specific, transfer event handler function
 * 
 * This function implements the platform specific I2C driver transfer event 
 * callback prototype (if supported). So, this is the callback function which gets 
 * registered by MCP4XCXFX_I2C_TransferEventHandlerSet() to the I2C driver,
 * as I2C event callback. 
 * This function process the received parameters and then calls the event callback
 * function implemented by the MCP4XCXFX library, which has a more generic API.
 * @param i2c_event [in] - i2c event ID as defined by the platform I2C driver
 * @param i2c_transferHandle [in] - i2c transfer handle, as defined by the platform I2C driver
 * @param pi2c_context [in] - transparent pointer to the MCP4XCXFX_I2C_CONTEXT structure 
 *                            holding the I2C attributes related to one I2C device.
 */
static inline void MCP4XCXFX_I2CDRV_EventHandler(DRV_I2C_TRANSFER_EVENT i2c_event, 
                                                 DRV_I2C_TRANSFER_HANDLE i2c_transferHandle,         //pi2c_context->transferHandle
                                                 uintptr_t pi2c_context){                            //pi2c_context
    (((MCP4XCXFX_I2C_CONTEXT_P)pi2c_context)->pi2cEventHandler)(i2c_event, ((MCP4XCXFX_I2C_CONTEXT_P)pi2c_context)->pi2cEventHandlerContext);
}

/**
 * @brief Register the I2C transfer event callback function
 * 
 * This function uses the platform I2C driver specific API to register the 
 * MCP4XCXFX_I2CDRV_EventHandler() function as I2C event callback and uses the 
 * device I2C context structure to save the callback function implemented by 
 * the MCP4XCXFX library along with the callback function context parameter.
 * @param pi2c_context [in, out] - pointer to the MCP4XCXFX_I2C_CONTEXT structure 
 *                            holding the I2C attributes related to one I2C device.
 * @param eventHandler [in] - pointer to the callback function implemented by 
 *                            the MCP4XCXFX library (MCP4XCXFX_I2C_TRANSFER_EVENT_HANDLER_P)
 * @param context [i] - transparent pointer to the context object which is returned 
 *                      back as parameter to the MCP4XCXFX event handler.
 * @return 
 *  - *true* - if the callback is successfully registered with the I2C driver
 *  - *false* - if the pi2c_context->i2cHandle is invalid (MCP4XCXFX_I2C_HANDLE_INVALID)
 *  - *false* - if the i2c driver does not support event handler registration
 *    (pi2c_context->i2cTransferCallbackSet is NULL)
 */
static inline bool MCP4XCXFX_I2C_TransferEventHandlerSet(
    const MCP4XCXFX_I2C_CONTEXT_P pi2c_context,                     //&(pdevice->i2c_context)
    const MCP4XCXFX_I2C_TRANSFER_EVENT_HANDLER_P eventHandler,      //MCP4XCXFX_I2CEventHandler()
    const uintptr_t context                                         //pdevice
){
    pi2c_context->pi2cEventHandler = eventHandler;
    pi2c_context->pi2cEventHandlerContext = context;
    if( (pi2c_context->i2cHandle != DRV_I2C_HANDLE_INVALID) &&
        (pi2c_context->i2cTransferCallbackSet != NULL) ){
         pi2c_context->i2cTransferCallbackSet( pi2c_context->i2cHandle, 
                                                (DRV_I2C_TRANSFER_EVENT_HANDLER)MCP4XCXFX_I2CDRV_EventHandler, 
                                                (uintptr_t)pi2c_context);
        return true;    //i2c event callback registered with success
    }else{
        return false;   //i2c event callback NOT registered
    }
}

#ifdef	__cplusplus
}
#endif /* __cplusplus */

#endif	// _MCP4XCXFX_I2C_H

/**
  End of File
*/
