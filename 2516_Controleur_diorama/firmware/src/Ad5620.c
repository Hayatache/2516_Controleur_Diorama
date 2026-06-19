#include "app.h"
#include "Mc32SpiUtil.h"
#include <stdint.h>
#include <stdbool.h>
#include "Ad5620.h"

/*
    IMPORTANT :
    - AD5620 = mot SPI 16 bits
    - Format : PD1 PD0 D11 D10 D9 D8 D7 D6 D5 D4 D3 D2 D1 D0 X X
    - Mise à jour sur le 16e front descendant de SCLK
    - Il faut piloter SYNC en GPIO
*/
/* ------------------------------------------------------------------
   A ADAPTER A TON HARDWARE
   ------------------------------------------------------------------ */

/* ------------------------------------------------------------------
   Initialisation GPIO SYNC
   ------------------------------------------------------------------ */
void AD5620_Init(void)
{
    AD5620_CS_OutputEnable();
    AD5620_CS_HIGH();     // SYNC idle à l'état haut
}

/* ------------------------------------------------------------------
   Envoi brut 16 bits au DAC
   ------------------------------------------------------------------ */
void AD5620_WriteRaw16(uint16_t frame)
{
    uint8_t msb = (uint8_t)(frame >> 8);
    uint8_t lsb = (uint8_t)(frame & 0xFF);

    PLIB_PORTS_PinWrite(PORTS_ID_0, CS_SPI_DAC_PORT, CS_SPI_DAC_PIN, false);

#if AD5620_USE_SPI1
//    spi_write1(0xAA);
//    spi_write1(0xAA);
    spi_write1(msb);
    spi_write1(lsb);
#else
    //spi_write2(msb);
    //spi_write2(lsb);
#endif

    PLIB_PORTS_PinWrite(PORTS_ID_0, CS_SPI_DAC_PORT, CS_SPI_DAC_PIN, true);
}

/* ------------------------------------------------------------------
   Construit et envoie la trame :
   bits [15:14] = mode
   bits [13:2]  = code 12 bits
   bits [1:0]   = don't care
   ------------------------------------------------------------------ */
void AD5620_WriteCode(uint16_t code12, AD5620_Mode_t mode)
{
    uint16_t frame;

    code12 &= 0x0FFF;

    frame  = ((uint16_t)(mode & 0x03) << 14);
    frame |= (uint16_t)(code12 << 2);

    AD5620_WriteRaw16(frame);
}

void AD5620_SetZero(void)
{
    AD5620_WriteCode(0x000, AD5620_MODE_NORMAL);
}

void AD5620_SetMidscale(void)
{
    AD5620_WriteCode(0x800, AD5620_MODE_NORMAL);
}

void AD5620_SetFullScale(void)
{
    AD5620_WriteCode(0xFFF, AD5620_MODE_NORMAL);
}

uint16_t AD5620_VoltageToCode(float voltage)
{
    float code_f;

    if (voltage <= 0.0f)
        return 0;

    if (voltage >= 2.5f)
        return 0x0FFF;

    code_f = (voltage / 2.5f) * 4095.0f;

    return (uint16_t)(code_f + 0.5f);
}

void AD5620_SetVoltage(float voltage)
{
    uint16_t code = AD5620_VoltageToCode(voltage);
    AD5620_WriteCode(code, AD5620_MODE_NORMAL);
}


void Dac_Write( uint16_t ech)
{
    //pr?paration valeur 16 bits ? envoyer
    
    ech = ech <<2 ;
    ech &= 0x3FFC;
    
    spi_write(ech >> 8);
    spi_write(ech);
}

void spi_write( uint8_t Val){
   int SpiBusy;
   
   PLIB_SPI_BufferWrite(SPI_ID_1, Val);
   do {
     SpiBusy =  PLIB_SPI_IsBusy(SPI_ID_1) ;
   } while (SpiBusy == 1);
}