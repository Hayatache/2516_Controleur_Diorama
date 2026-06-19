/* ************************************************************************** */
/** Descriptive File Name

  @Company
    Company Name

  @File Name
    filename.h

  @Summary
    Brief description of the file.

  @Description
    Describe the purpose of this file.
 */
/* ************************************************************************** */

#ifndef _Ad5620_H    /* Guard against multiple inclusion */
#define _Ad5620_H

// Ad5620.c
#include "app.h"
#include "Mc32SpiUtil.h"
#include <stdint.h>
#include <stdbool.h>
#ifndef AD5620_H
#define AD5620_H

#include <stdint.h>
#include <stdbool.h>
#include "system_config/default/system_definitions.h"

/* Choix SPI */
#define AD5620_USE_SPI1  1

/* GPIO SYNC : à adapter à ta carte */
#define AD5620_CS_OutputEnable()   SYS_PORTS_PinDirectionSelect(PORTS_ID_0, SYS_PORTS_DIRECTION_OUTPUT, PORT_CHANNEL_B, PORTS_BIT_POS_0)
#define AD5620_CS_HIGH()           SYS_PORTS_PinSet(PORTS_ID_0, PORT_CHANNEL_B, PORTS_BIT_POS_0)
#define AD5620_CS_LOW()            SYS_PORTS_PinClear(PORTS_ID_0, PORT_CHANNEL_B, PORTS_BIT_POS_0)

typedef enum
{
    AD5620_MODE_NORMAL        = 0x0,
    AD5620_MODE_PD_1K_TO_GND  = 0x1,
    AD5620_MODE_PD_100K_GND   = 0x2,
    AD5620_MODE_TRISTATE      = 0x3
} AD5620_Mode_t;

void AD5620_Init(void);

void AD5620_WriteRaw16(uint16_t frame);
void AD5620_WriteCode(uint16_t code12, AD5620_Mode_t mode);

void AD5620_SetZero(void);
void AD5620_SetMidscale(void);
void AD5620_SetFullScale(void);

uint16_t AD5620_VoltageToCode(float voltage);
void AD5620_SetVoltage(float voltage);

void Dac_Write( uint16_t ech);
void spi_write( uint8_t Val);
#endif
#ifdef __cplusplus
}
#endif

#endif /* _EXAMPLE_FILE_NAME_H */

/* *****************************************************************************
 End of File
 */
