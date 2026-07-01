/**
 * @file main.h
 * @brief Main header file for MSP432E401Y ADS1278 USB CDC Firmware
 * 
 * Controller: MSP432E401Y
 * SDK: MSP432E4 SDK V 4.20.0.12
 * 
 * This firmware reads data from ADS1278 ADC and sends it over USB CDC
 */

#ifndef MAIN_H
#define MAIN_H

#include <stdint.h>
#include <stdbool.h>

/* ============================================================================
 *                              CONFIGURATION
 * ============================================================================ */

/* Supported sampling rates in SPS (Samples Per Second) */
#define SAMPLE_RATE_250     250
#define SAMPLE_RATE_500     500
#define SAMPLE_RATE_1000    1000

/* Default sampling rate */
#define DEFAULT_SAMPLE_RATE SAMPLE_RATE_1000

/* USB CDC Configuration */
#define USB_CDC_BUFFER_SIZE     512
#define USB_TX_BUFFER_SIZE      1024
#define USB_RX_BUFFER_SIZE      256

/* ADS1278 Configuration */
#define ADS1278_NUM_CHANNELS    8
#define ADS1278_DATA_BITS       24

/* DRDY (Data Ready) pin configuration */
#define ADS1278_DRDY_PORT       GPIO_PORTC_BASE
#define ADS1278_DRDY_PIN        GPIO_PIN_0

/* SPI Configuration for ADS1278 */
#define ADS1278_SPI_BASE        SSIBASE
#define ADS1278_SPI_PERIPH      SYSCTL_PERIPH_SSI0
#define ADS1278_SPI_GPIO        GPIO_PORTA_BASE
#define ADS1278_SPI_CLK_PIN     GPIO_PIN_2    /* SSI0CLK */
#define ADS1278_SPI_MISO_PIN    GPIO_PIN_3    /* SSI0XDAT0 */
#define ADS1278_SPI_MOSI_PIN    GPIO_PIN_4    /* SSI0XDAT1 */
#define ADS1278_SPI_CS_PIN      GPIO_PIN_5    /* CS - GPIO controlled */

/* ============================================================================
 *                              TYPE DEFINITIONS
 * ============================================================================ */

/**
 * @brief Sampling rate enumeration
 */
typedef enum
{
    SAMPLE_RATE_INDEX_250 = 0,
    SAMPLE_RATE_INDEX_500,
    SAMPLE_RATE_INDEX_1000,
    SAMPLE_RATE_INDEX_COUNT
} SampleRateIndex_t;

/**
 * @brief ADC Data structure
 */
typedef struct
{
    int32_t channelData[ADS1278_NUM_CHANNELS];  /* 24-bit data stored as 32-bit */
    uint32_t timestamp;
    bool dataReady;
} ADCData_t;

/**
 * @brief USB Command structure
 */
typedef enum
{
    USB_CMD_SET_SAMPLE_RATE = 0x01,
    USB_CMD_GET_SAMPLE_RATE = 0x02,
    USB_CMD_START_ACQUISITION = 0x03,
    USB_CMD_STOP_ACQUISITION = 0x04,
    USB_CMD_GET_STATUS = 0x05
} USBCommand_t;

/**
 * @brief System status structure
 */
typedef struct
{
    uint32_t currentSampleRate;
    bool isAcquiring;
    bool usbConnected;
    uint32_t sampleCount;
    uint32_t errorCount;
} SystemStatus_t;

/* ============================================================================
 *                         GLOBAL VARIABLES
 * ============================================================================ */

extern volatile ADCData_t g_adcData;
extern volatile SystemStatus_t g_systemStatus;
extern volatile bool g_dataReadyFlag;
extern volatile bool g_usbTxReady;

/* ============================================================================
 *                         FUNCTION PROTOTYPES
 * ============================================================================ */

/* Initialization functions */
void SystemInit_Custom(void);
void ClockConfig(void);
void GPIOConfig(void);
void SPIConfig(void);
void TimerConfig(uint32_t sampleRate);
void USBConfig(void);
void InterruptConfig(void);

/* ADS1278 functions */
void ADS1278_Init(void);
void ADS1278_StartConversion(void);
void ADS1278_StopConversion(void);
bool ADS1278_ReadData(int32_t *pData);

/* USB CDC functions */
void USB_SendData(const uint8_t *pData, uint32_t length);
void USB_SendString(const char *pString);
void USB_ProcessCommands(void);

/* Application functions */
void SetSampleRate(uint32_t sampleRate);
uint32_t GetSampleRate(void);
void StartAcquisition(void);
void StopAcquisition(void);
SystemStatus_t GetSystemStatus(void);

#endif /* MAIN_H */
