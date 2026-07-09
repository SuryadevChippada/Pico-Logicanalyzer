MCP4XCXFX generic C API library
-------------------------------------------------------------------
Contents
-------------------------------------------------------------------
- A. Supported Microchip Devices
- B. System Compatibility
- C. Important Information
- D. Revision History
- E. Contact Information

-------------------------------------------------------------------
A. Supported Microchip Devices
-------------------------------------------------------------------
This library supports the following Microchip devices:
- MCP4XCXFX DAC devices with I2C communication interface:
    MCP47FEB01, MCP47FEB02, MCP47FEB04, MCP47FEB08,
    MCP47FEB11, MCP47FEB12, MCP47FEB14, MCP47FEB18,
    MCP47FEB21, MCP47FEB22, MCP47FEB24, MCP47FEB28,
    MCP47FVB01, MCP47FVB02, MCP47FVB04, MCP47FVB08,
    MCP47FVB11, MCP47FVB12, MCP47FVB14, MCP47FVB18,
    MCP47FVB21, MCP47FVB22, MCP47FVB24, MCP47FVB28,
    MCP47CMB01, MCP47CMB02, MCP47CMB04, MCP47CMB08,
    MCP47CMB11, MCP47CMB12, MCP47CMB14, MCP47CMB18,
    MCP47CMB21, MCP47CMB22, MCP47CMB24, MCP47CMB28,
    MCP47CVB01, MCP47CVB02, MCP47CVB04, MCP47CVB08,
    MCP47CVB11, MCP47CVB12, MCP47CVB14, MCP47CVB18,
    MCP47CVB21, MCP47CVB22, MCP47CVB24, MCP47CVB28,
    MCP47CMD01, MCP47CMD02, MCP47CMD11, MCP47CMD12,
    MCP47CMD21, MCP47CMD22, MCP47CVD01, MCP47CVD02,
    MCP47CVD11, MCP47CVD12, MCP47CVD21, MCP47CVD22.    
- MCP4XCXFX DAC devices with SPI communication interface:
    MCP48FEB01, MCP48FEB02, MCP48FEB04, MCP48FEB08,
    MCP48FEB11, MCP48FEB12, MCP48FEB14, MCP48FEB18,
    MCP48FEB21, MCP48FEB22, MCP48FEB24, MCP48FEB28,
    MCP48FVB01, MCP48FVB02, MCP48FVB04, MCP48FVB08,
    MCP48FVB11, MCP48FVB12, MCP48FVB14, MCP48FVB18,
    MCP48FVB21, MCP48FVB22, MCP48FVB24, MCP48FVB28,
    MCP48CMB01, MCP48CMB02, MCP48CMB04, MCP48CMB08,
    MCP48CMB11, MCP48CMB12, MCP48CMB14, MCP48CMB18,
    MCP48CMB21, MCP48CMB22, MCP48CMB24, MCP48CMB28,
    MCP48CVB01, MCP48CVB02, MCP48CVB04, MCP48CVB08,
    MCP48CVB11, MCP48CVB12, MCP48CVB14, MCP48CVB18,
    MCP48CVB21, MCP48CVB22, MCP48CVB24, MCP48CVB28,
    MCP48CMD01, MCP48CMD02, MCP48CMD11, MCP48CMD12,
    MCP48CMD21, MCP48CMD22, MCP48CVD01, MCP48CVD02,
    MCP48CVD11, MCP48CVD12, MCP48CVD21, MCP48CVD22.

-------------------------------------------------------------------
B. System Compatibility
-------------------------------------------------------------------
This library was validated using:
Operating System:  Microsoft Windows 11, version 22H2
Development tool: MPLAB X IDE v6.15
MCU platforms:
- SAME51J20A Curiosity Nano Evaluation Kit

-------------------------------------------------------------------
C. Important Information   
-------------------------------------------------------------------
******* MCP4XCXFX DAC generic C API library *******

The library archive includes:
-	MCP4XCXFX.c
-	MCP4XCXFX.h
-	MCP4XCXFX_i2c.h
-	MCP4XCXFX_spi.h
-	MCP4XCXFX_platform.h
-	Documentation (Doxygen html + pdf)
-	Example application for 32-bit ARM microcontroller (SAME51J20A)

MCP4XCXFX_platform.h, MCP4XCXFX_i2c.h and MCP4XCXFX_spi.h contain
several platform dependent typedefs and functions that should be
replaced with user's platform specific information.

-------------------------------------------------------------------
D. Revision History
-------------------------------------------------------------------
Version 1.0 (08-Oct-2025):
 - Initial public release of the library.

E. Contact Information
-------------------------------------------------------------------
Main Website:         https://www.microchip.com

Technical Support:    https://microchip.my.site.com/s/