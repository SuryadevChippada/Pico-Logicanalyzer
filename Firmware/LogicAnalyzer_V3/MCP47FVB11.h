
#ifndef MCP47FVB11_H
#define MCP47FVB11_H


#include "MCP4XCXFX.h"

/************ I2C DATA ************/

typedef enum MCP47FVB11_ADR{
    MCP47FVB11_A0 = 0x60;
    MCP47FVB11_A1 = 0x61;
    MCP47FVB11_A2 = 0x62;
    MCP47FVB11_A3 = 0x63;
};


uint8_t mcp47fvb11_initialize();
uint8_t mcp47fvb11_read_register();
uint8_t mcp47fvb11_write_register();
uint8_t mcp47fvb11_set_mV();



#endif