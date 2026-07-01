/**
 * @file ads1278.c
 * @brief ADS1278 ADC driver for MSP432E401Y
 * 
 * This file contains the driver functions for interfacing with the
 * ADS1278 8-channel, 24-bit delta-sigma ADC.
 */

#include <stdint.h>
#include <stdbool.h>
#include "main.h"

/* TI DriverLib includes */
#include "driverlib.h"

/* ============================================================================
 *                         ADS1278 REGISTER DEFINITIONS
 * ============================================================================ */

/* Command opcodes */
#define ADS1278_CMD_WAKEUP      0x00    /* Wakeup from standby */
#define ADS1278_CMD_STANDBY     0x04    /* Enter standby mode */
#define ADS1278_CMD_RESET       0x06    /* Reset the device */
#define ADS1278_CMD_RDATA       0x10    /* Read data */
#define ADS1278_CMD_RREG        0x20    /* Read register */
#define ADS1278_CMD_WREG        0x40    /* Write register */

/* Register addresses */
#define ADS1278_REG_MODE        0x00    /* Mode register */
#define ADS1278_REG_CONFIG      0x01    /* Configuration register */
#define ADS1278_REG_GPIO        0x02    /* GPIO control register */

/* Mode register bits */
#define ADS1278_MODE_DRATE_MASK 0x07    /* Data rate mask */
#define ADS1278_MODE_DRATE_250  0x00    /* 250 SPS */
#define ADS1278_MODE_DRATE_500  0x01    /* 500 SPS */
#define ADS1278_MODE_DRATE_1000 0x02    /* 1000 SPS */
#define ADS1278_MODE_CLK_EN     0x08    /* Clock enable */
#define ADS1278_MODE_SINGLE     0x10    /* Single conversion mode */
#define ADS1278_MODE_CONTINUOUS 0x00    /* Continuous conversion mode */

/* Configuration register bits */
#define ADS1278_CONFIG_GAIN_MASK 0x07   /* Gain setting mask */
#define ADS1278_CONFIG_GAIN_1   0x00    /* Gain = 1 */
#define ADS1278_CONFIG_VREFINT  0x08    /* Internal VREF */
#define ADS1278_CONFIG_VREFEXT  0x00    /* External VREF */

/* ============================================================================
 *                         PRIVATE VARIABLES
 * ============================================================================ */

/* Current data rate setting */
static uint8_t g_ui8DataRate = ADS1278_MODE_DRATE_1000;

/* ============================================================================
 *                         PRIVATE FUNCTIONS
 * ============================================================================ */

/**
 * @brief Write to ADS1278 register
 * 
 * @param ui8RegAddr Register address
 * @param pui8Data Pointer to data to write
 * @param ui8Length Number of bytes to write
 */
static void ADS1278_WriteRegister(uint8_t ui8RegAddr, uint8_t *pui8Data, 
                                  uint8_t ui8Length)
{
    uint8_t i;
    
    /* Assert CS */
    GPIOPinWrite(ADS1278_SPI_GPIO, ADS1278_SPI_CS_PIN, 0);
    
    /* Send write command with register address */
    SSIDataPut(ADS1278_SPI_BASE, (ADS1278_CMD_WREG | (ui8RegAddr & 0x0F)));
    
    /* Wait for TX to complete */
    while(SSIBusy(ADS1278_SPI_BASE))
    {
    }
    
    /* Send data bytes */
    for(i = 0; i < ui8Length; i++)
    {
        SSIDataPut(ADS1278_SPI_BASE, pui8Data[i]);
    }
    
    /* Wait for TX to complete */
    while(SSIBusy(ADS1278_SPI_BASE))
    {
    }
    
    /* Deassert CS */
    GPIOPinWrite(ADS1278_SPI_GPIO, ADS1278_SPI_CS_PIN, ADS1278_SPI_CS_PIN);
}

/**
 * @brief Read from ADS1278 register
 * 
 * @param ui8RegAddr Register address
 * @param pui8Data Pointer to buffer to store read data
 * @param ui8Length Number of bytes to read
 */
static void ADS1278_ReadRegister(uint8_t ui8RegAddr, uint8_t *pui8Data, 
                                 uint8_t ui8Length)
{
    uint8_t i;
    uint32_t ui32Data;
    
    /* Assert CS */
    GPIOPinWrite(ADS1278_SPI_GPIO, ADS1278_SPI_CS_PIN, 0);
    
    /* Send read command with register address */
    SSIDataPut(ADS1278_SPI_BASE, (ADS1278_CMD_RREG | (ui8RegAddr & 0x0F)));
    
    /* Wait for TX to complete */
    while(SSIBusy(ADS1278_SPI_BASE))
    {
    }
    
    /* Dummy read for each byte */
    for(i = 0; i < ui8Length; i++)
    {
        SSIDataPut(ADS1278_SPI_BASE, 0x00);
    }
    
    /* Wait for RX to be ready and read data */
    for(i = 0; i < ui8Length; i++)
    {
        while(!SSIDataGetNonBlocking(ADS1278_SPI_BASE, &ui32Data))
        {
        }
        pui8Data[i] = (uint8_t)ui32Data;
    }
    
    /* Deassert CS */
    GPIOPinWrite(ADS1278_SPI_GPIO, ADS1278_SPI_CS_PIN, ADS1278_SPI_CS_PIN);
}

/**
 * @brief Send command to ADS1278
 * 
 * @param ui8Command Command opcode
 */
static void ADS1278_SendCommand(uint8_t ui8Command)
{
    /* Assert CS */
    GPIOPinWrite(ADS1278_SPI_GPIO, ADS1278_SPI_CS_PIN, 0);
    
    /* Send command */
    SSIDataPut(ADS1278_SPI_BASE, ui8Command);
    
    /* Wait for TX to complete */
    while(SSIBusy(ADS1278_SPI_BASE))
    {
    }
    
    /* Deassert CS */
    GPIOPinWrite(ADS1278_SPI_GPIO, ADS1278_SPI_CS_PIN, ADS1278_SPI_CS_PIN);
}

/* ============================================================================
 *                         PUBLIC FUNCTIONS
 * ============================================================================ */

/**
 * @brief Initialize ADS1278 ADC
 * 
 * Configures the ADS1278 for operation with default settings.
 */
void ADS1278_Init(void)
{
    uint8_t ui8ModeReg;
    
    /* Ensure CS is high (deselect) */
    GPIOPinWrite(ADS1278_SPI_GPIO, ADS1278_SPI_CS_PIN, ADS1278_SPI_CS_PIN);
    
    /* Small delay for power-up */
    SysCtlDelay(100000);
    
    /* Send reset command */
    ADS1278_SendCommand(ADS1278_CMD_RESET);
    
    /* Wait for reset to complete (minimum 18 clock cycles) */
    SysCtlDelay(1000);
    
    /* Configure mode register */
    /* Set continuous conversion mode with selected data rate */
    ui8ModeReg = g_ui8DataRate | ADS1278_MODE_CONTINUOUS;
    
    /* Write mode register */
    ADS1278_WriteRegister(ADS1278_REG_MODE, &ui8ModeReg, 1);
    
    /* Configure configuration register */
    /* Set gain = 1, external VREF */
    ui8ModeReg = ADS1278_CONFIG_GAIN_1 | ADS1278_CONFIG_VREFEXT;
    ADS1278_WriteRegister(ADS1278_REG_CONFIG, &ui8ModeReg, 1);
}

/**
 * @brief Start ADS1278 conversion
 * 
 * Puts the ADS1278 in continuous conversion mode.
 */
void ADS1278_StartConversion(void)
{
    uint8_t ui8ModeReg;
    
    /* Read current mode register */
    ADS1278_ReadRegister(ADS1278_REG_MODE, &ui8ModeReg, 1);
    
    /* Clear single bit for continuous mode */
    ui8ModeReg &= ~ADS1278_MODE_SINGLE;
    
    /* Write back to mode register */
    ADS1278_WriteRegister(ADS1278_REG_MODE, &ui8ModeReg, 1);
    
    /* Assert CS to enable data output */
    GPIOPinWrite(ADS1278_SPI_GPIO, ADS1278_SPI_CS_PIN, 0);
}

/**
 * @brief Stop ADS1278 conversion
 * 
 * Puts the ADS1278 in standby mode.
 */
void ADS1278_StopConversion(void)
{
    /* Deassert CS */
    GPIOPinWrite(ADS1278_SPI_GPIO, ADS1278_SPI_CS_PIN, ADS1278_SPI_CS_PIN);
    
    /* Send standby command */
    ADS1278_SendCommand(ADS1278_CMD_STANDBY);
}

/**
 * @brief Read data from ADS1278
 * 
 * Reads conversion data from all 8 channels.
 * 
 * @param pData Pointer to array to store channel data (8 x int32_t)
 * @return true if data was read successfully
 */
bool ADS1278_ReadData(int32_t *pData)
{
    uint32_t ui32Data;
    int32_t i32AdcValue;
    uint8_t i;
    uint8_t ui8Byte[3];
    
    if(!pData)
    {
        return false;
    }
    
    /* Assert CS if not already asserted */
    GPIOPinWrite(ADS1278_SPI_GPIO, ADS1278_SPI_CS_PIN, 0);
    
    /* Read data for all 8 channels */
    for(i = 0; i < ADS1278_NUM_CHANNELS; i++)
    {
        /* Read 24-bit data (3 bytes MSB first) */
        /* Note: In actual hardware, you may need to wait for DRDY */
        
        /* Read byte 1 (MSB) */
        while(!SSIDataGetNonBlocking(ADS1278_SPI_BASE, &ui32Data))
        {
        }
        ui8Byte[0] = (uint8_t)ui32Data;
        
        /* Read byte 2 (middle) */
        while(!SSIDataGetNonBlocking(ADS1278_SPI_BASE, &ui32Data))
        {
        }
        ui8Byte[1] = (uint8_t)ui32Data;
        
        /* Read byte 3 (LSB) */
        while(!SSIDataGetNonBlocking(ADS1278_SPI_BASE, &ui32Data))
        {
        }
        ui8Byte[2] = (uint8_t)ui32Data;
        
        /* Combine bytes into 24-bit value */
        i32AdcValue = ((int32_t)ui8Byte[0] << 16) | 
                      ((int32_t)ui8Byte[1] << 8) | 
                      ((int32_t)ui8Byte[2]);
        
        /* Sign-extend from 24-bit to 32-bit */
        if(i32AdcValue & 0x800000)
        {
            i32AdcValue |= 0xFF000000;
        }
        
        pData[i] = i32AdcValue;
    }
    
    /* Note: Don't deassert CS in continuous mode */
    /* The ADS1278 will continue outputting data for next conversions */
    
    return true;
}

/**
 * @brief Set ADS1278 data rate
 * 
 * @param ui32SampleRate Desired sample rate (250, 500, or 1000 SPS)
 */
void ADS1278_SetDataRate(uint32_t ui32SampleRate)
{
    uint8_t ui8ModeReg;
    
    /* Determine data rate setting */
    switch(ui32SampleRate)
    {
        case SAMPLE_RATE_250:
            g_ui8DataRate = ADS1278_MODE_DRATE_250;
            break;
            
        case SAMPLE_RATE_500:
            g_ui8DataRate = ADS1278_MODE_DRATE_500;
            break;
            
        case SAMPLE_RATE_1000:
            g_ui8DataRate = ADS1278_MODE_DRATE_1000;
            break;
            
        default:
            g_ui8DataRate = ADS1278_MODE_DRATE_1000;
            break;
    }
    
    /* Read current mode register */
    ADS1278_ReadRegister(ADS1278_REG_MODE, &ui8ModeReg, 1);
    
    /* Update data rate bits */
    ui8ModeReg = (ui8ModeReg & ~ADS1278_MODE_DRATE_MASK) | g_ui8DataRate;
    
    /* Write back to mode register */
    ADS1278_WriteRegister(ADS1278_REG_MODE, &ui8ModeReg, 1);
}

/**
 * @brief Check if ADS1278 data is ready
 * 
 * @return true if data is ready, false otherwise
 */
bool ADS1278_IsDataReady(void)
{
    uint32_t ui32DRDY;
    
    /* Read DRDY pin status */
    ui32DRDY = GPIOPinRead(ADS1278_DRDY_PORT, ADS1278_DRDY_PIN);
    
    /* DRDY is active low */
    return (ui32DRDY == 0);
}

/**
 * @brief Wait for ADS1278 data ready
 * 
 * Blocks until DRDY signal goes low.
 */
void ADS1278_WaitForDataReady(void)
{
    while(!ADS1278_IsDataReady())
    {
        /* Wait for DRDY */
    }
}
