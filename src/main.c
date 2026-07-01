/**
 * @file main.c
 * @brief Main application file for MSP432E401Y ADS1278 USB CDC Firmware
 * 
 * This is the main entry point and application loop for the firmware.
 * It initializes all peripherals and handles the main data acquisition loop.
 */

#include <stdint.h>
#include <stdbool.h>
#include "main.h"

/* TI DriverLib includes */
#include "driverlib.h"
#include "usblib.h"
#include "usbcdc.h"
#include "usb-ids.h"
#include "device_usb.h"

/* ============================================================================
 *                         GLOBAL VARIABLES
 * ============================================================================ */

volatile ADCData_t g_adcData = {0};
volatile SystemStatus_t g_systemStatus = {0};
volatile bool g_dataReadyFlag = false;
volatile bool g_usbTxReady = false;
volatile bool g_usbConnected = false;

/* Current sampling rate */
static uint32_t g_currentSampleRate = DEFAULT_SAMPLE_RATE;

/* Acquisition state */
static volatile bool g_isAcquiring = false;

/* USB Buffer */
static uint8_t g_usbTxBuffer[USB_TX_BUFFER_SIZE];
static uint8_t g_usbRxBuffer[USB_RX_BUFFER_SIZE];

/* ============================================================================
 *                         USB CDC CALLBACKS
 * ============================================================================ */

/**
 * @brief USB Event Callback function
 */
uint32_t USBEventCallback(uint32_t ui32EventType, uint32_t ui32EventData)
{
    switch(ui32EventType)
    {
        case USB_EVENT_CONNECTED:
            g_usbConnected = true;
            g_systemStatus.usbConnected = true;
            break;
            
        case USB_EVENT_DISCONNECTED:
            g_usbConnected = false;
            g_systemStatus.usbConnected = false;
            g_isAcquiring = false;
            break;
            
        case USB_EVENT_SUSPEND:
            break;
            
        case USB_EVENT_RESUME:
            break;
            
        default:
            break;
    }
    
    return 0;
}

/**
 * @brief USB RX Callback - Called when data is received from PC
 */
void USBRxCallback(void *pvCBData, uint32_t ui32EventType, 
                   uint32_t ui32EventData, void *pvEventData)
{
    /* Data received, will be processed in main loop */
    g_dataReadyFlag = true;
}

/**
 * @brief USB TX Callback - Called when TX buffer is free
 */
void USBTxCallback(void *pvCBData, uint32_t ui32EventType, 
                   uint32_t ui32EventData, void *pvEventData)
{
    g_usbTxReady = true;
}

/* ============================================================================
 *                         INITIALIZATION FUNCTIONS
 * ============================================================================ */

/**
 * @brief Configure system clock
 * 
 * Configures the MSP432E401Y to run at 120 MHz
 */
void ClockConfig(void)
{
    /* Enable main oscillator */
    SysCtlLDOSet(SYSCTL_LDO_1_2V);
    SysCtlMainOscConfigure(SYSCTL_MAIN_OSC_MAINOSC | 
                          SYSCTL_MAIN_OSC_CLEAR_MOSC |
                          SYSCTL_MAIN_OSC_25MHZ);
    
    /* Wait for main oscillator to stabilize */
    SysCtlDelay(16000000);
    
    /* Configure PLL for 120 MHz operation */
    SysCtlPLLConfigSet(SYSCTL_PLL_INPUT_25MHZ | SYSCTL_PLL_OUTPUT_120MHZ);
    
    /* Enable PLL */
    SysCtlPLLEnable();
    
    /* Wait for PLL to lock */
    while(!SysCtlPLLStatus())
    {
    }
    
    /* Set system clock divider */
    SysCtlClockSet(SYSCTL_SYSDIV_1 | SYSCTL_USE_PLL);
}

/**
 * @brief Configure GPIO pins
 */
void GPIOConfig(void)
{
    /* Enable GPIO ports */
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOB);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOC);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOD);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOE);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOG);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOH);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOJ);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOK);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOL);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOM);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPION);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOP);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOQ);
    
    /* Wait for peripherals to be ready */
    SysCtlDelay(10);
    
    /* Configure ADS1278 DRDY pin as input */
    GPIOPinTypeGPIOInput(ADS1278_DRDY_PORT, ADS1278_DRDY_PIN);
    GPIOPadConfigSet(ADS1278_DRDY_PORT, ADS1278_DRDY_PIN,
                    GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD);
    
    /* Configure SPI pins */
    GPIOPinConfigure(GPIO_PA2_SSI0CLK);
    GPIOPinConfigure(GPIO_PA3_SSI0XDAT0);
    GPIOPinConfigure(GPIO_PA4_SSI0XDAT1);
    GPIOPinTypeSSI(ADS1278_SPI_GPIO, 
                  ADS1278_SPI_CLK_PIN | 
                  ADS1278_SPI_MISO_PIN | 
                  ADS1278_SPI_MOSI_PIN);
    
    /* Configure CS pin as GPIO output */
    GPIOPinTypeGPIOOutput(ADS1278_SPI_GPIO, ADS1278_SPI_CS_PIN);
    GPIOPinWrite(ADS1278_SPI_GPIO, ADS1278_SPI_CS_PIN, ADS1278_SPI_CS_PIN);
    
    /* Configure USB pins */
    SysCtlPeripheralEnable(SYSCTL_PERIPH_USB0);
    GPIOPinConfigure(GPIO_PB0_USBEPEN);
    GPIOPinConfigure(GPIO_PB1_USBPFAULT);
    GPIOPinTypeUSBDigital(GPIO_PORTB_BASE, GPIO_PIN_0 | GPIO_PIN_1);
}

/**
 * @brief Configure SPI for ADS1278 communication
 */
void SPIConfig(void)
{
    /* Enable SSI0 peripheral */
    SysCtlPeripheralEnable(ADS1278_SPI_PERIPH);
    
    /* Wait for SSI0 to be ready */
    SysCtlDelay(10);
    
    /* Configure SSI0 
     * ADS1278 uses SPI Mode 3 (CPOL=1, CPHA=1)
     * Clock polarity high, clock phase second edge
     */
    SSIConfigSetExpClk(ADS1278_SPI_BASE, 
                      SysCtlClockGet(),
                      8000000,           /* 8 MHz SPI clock */
                      SSI_MODE_MASTER,
                      SSI_MODE_FRF_MOTOROLA,
                      24);               /* 24-bit data */
    
    /* Enable SSI0 */
    SSIEnable(ADS1278_SPI_BASE);
}

/**
 * @brief Configure timer for sampling
 * @param sampleRate Desired sampling rate in SPS
 */
void TimerConfig(uint32_t sampleRate)
{
    uint32_t timerLoadValue;
    
    /* Enable Timer0 */
    SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER0);
    
    /* Wait for Timer0 to be ready */
    SysCtlDelay(10);
    
    /* Calculate timer load value based on sample rate */
    /* Timer clock = System clock / 2 = 60 MHz */
    timerLoadValue = (SysCtlClockGet() / 2) / sampleRate;
    
    /* Configure Timer0 as periodic timer */
    TimerConfigure(TIMER0_BASE, TIMER_CFG_PERIODIC);
    TimerLoadSet(TIMER0_BASE, TIMER_A, timerLoadValue - 1);
    
    /* Clear timer interrupt */
    TimerIntClear(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
    
    /* Enable timer interrupt */
    TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
    
    /* Enable timer in NVIC */
    IntEnable(INT_TIMER0A);
}

/**
 * @brief Configure USB CDC
 */
void USBConfig(void)
{
    /* USB initialization will be done in main after enabling interrupts */
}

/**
 * @brief Configure interrupts
 */
void InterruptConfig(void)
{
    /* Set priority for Timer0 interrupt */
    IntPrioritySet(INT_TIMER0A, 0x40);
    
    /* Set priority for DRDY interrupt */
    IntPrioritySet(INT_GPIOC0, 0x20);
    
    /* Enable master interrupt */
    IntMasterEnable();
}

/* ============================================================================
 *                     ADS1278 CONTROL FUNCTIONS
 * ============================================================================ */

/**
 * @brief Initialize ADS1278 ADC
 */
void ADS1278_Init(void)
{
    /* Ensure CS is high (deselect) */
    GPIOPinWrite(ADS1278_SPI_GPIO, ADS1278_SPI_CS_PIN, ADS1278_SPI_CS_PIN);
    
    /* Small delay */
    SysCtlDelay(100);
    
    /* ADS1278 initialization sequence would go here */
    /* This depends on your specific configuration requirements */
    
    /* For now, we'll just ensure the SPI is configured correctly */
}

/**
 * @brief Start ADS1278 conversion
 */
void ADS1278_StartConversion(void)
{
    /* Assert CS to start communication */
    GPIOPinWrite(ADS1278_SPI_GPIO, ADS1278_SPI_CS_PIN, 0);
    
    /* Start conversion command would be sent here if needed */
    /* ADS1278 can be configured for continuous conversion mode */
}

/**
 * @brief Stop ADS1278 conversion
 */
void ADS1278_StopConversion(void)
{
    /* Deassert CS */
    GPIOPinWrite(ADS1278_SPI_GPIO, ADS1278_SPI_CS_PIN, ADS1278_SPI_CS_PIN);
}

/**
 * @brief Read data from ADS1278
 * @param pData Pointer to array to store channel data
 * @return true if data was read successfully
 */
bool ADS1278_ReadData(int32_t *pData)
{
    uint32_t dataMSB, dataLSB;
    int32_t adcValue;
    int i;
    
    /* Assert CS */
    GPIOPinWrite(ADS1278_SPI_GPIO, ADS1278_SPI_CS_PIN, 0);
    
    /* Read data for all 8 channels */
    for(i = 0; i < ADS1278_NUM_CHANNELS; i++)
    {
        /* Read 24-bit data (3 bytes) */
        /* Note: Actual implementation depends on ADS1278 data format */
        SSIDataGetNonBlocking(ADS1278_SPI_BASE, &dataMSB);
        
        /* Convert 24-bit signed to 32-bit signed */
        if(dataMSB & 0x800000)
        {
            adcValue = dataMSB | 0xFF000000;  /* Sign extend */
        }
        else
        {
            adcValue = dataMSB & 0x00FFFFFF;
        }
        
        pData[i] = adcValue;
    }
    
    /* Deassert CS */
    GPIOPinWrite(ADS1278_SPI_GPIO, ADS1278_SPI_CS_PIN, ADS1278_SPI_CS_PIN);
    
    return true;
}

/* ============================================================================
 *                     APPLICATION FUNCTIONS
 * ============================================================================ */

/**
 * @brief Set the ADC sampling rate
 * @param sampleRate Desired sample rate (250, 500, or 1000 SPS)
 */
void SetSampleRate(uint32_t sampleRate)
{
    /* Validate sample rate */
    if((sampleRate != SAMPLE_RATE_250) && 
       (sampleRate != SAMPLE_RATE_500) && 
       (sampleRate != SAMPLE_RATE_1000))
    {
        g_systemStatus.errorCount++;
        return;
    }
    
    /* Stop timer if running */
    TimerDisable(TIMER0_BASE, TIMER_A);
    
    /* Update sample rate */
    g_currentSampleRate = sampleRate;
    g_systemStatus.currentSampleRate = sampleRate;
    
    /* Reconfigure timer with new rate */
    TimerConfig(sampleRate);
    
    /* Send confirmation over USB */
    USB_SendString("Sample rate set to ");
    
    /* Note: In actual implementation, convert number to string */
}

/**
 * @brief Get current sampling rate
 * @return Current sample rate in SPS
 */
uint32_t GetSampleRate(void)
{
    return g_currentSampleRate;
}

/**
 * @brief Start data acquisition
 */
void StartAcquisition(void)
{
    if(!g_isAcquiring)
    {
        g_isAcquiring = true;
        g_systemStatus.isAcquiring = true;
        
        /* Enable timer to start sampling */
        TimerEnable(TIMER0_BASE, TIMER_A);
        
        /* Start ADS1278 */
        ADS1278_StartConversion();
    }
}

/**
 * @brief Stop data acquisition
 */
void StopAcquisition(void)
{
    if(g_isAcquiring)
    {
        g_isAcquiring = false;
        g_systemStatus.isAcquiring = false;
        
        /* Disable timer */
        TimerDisable(TIMER0_BASE, TIMER_A);
        
        /* Stop ADS1278 */
        ADS1278_StopConversion();
    }
}

/**
 * @brief Get system status
 * @return Current system status
 */
SystemStatus_t GetSystemStatus(void)
{
    return g_systemStatus;
}

/* ============================================================================
 *                         USB COMMUNICATION
 * ============================================================================ */

/**
 * @brief Send data over USB CDC
 * @param pData Pointer to data buffer
 * @param length Number of bytes to send
 */
void USB_SendData(const uint8_t *pData, uint32_t length)
{
    if(g_usbConnected)
    {
        /* Wait for TX to be ready (non-blocking in real implementation) */
        while(!g_usbTxReady)
        {
        }
        
        g_usbTxReady = false;
        
        /* Send data */
        USBBufPtr = (uint8_t *)pData;
        USBTxPacket(CDC_DEV_ENDPOINT, length);
    }
}

/**
 * @brief Send string over USB CDC
 * @param pString Null-terminated string to send
 */
void USB_SendString(const char *pString)
{
    if(g_usbConnected && pString)
    {
        uint32_t len = 0;
        const char *p = pString;
        
        /* Calculate string length */
        while(*p++) len++;
        
        USB_SendData((const uint8_t *)pString, len);
    }
}

/**
 * @brief Process USB commands from PC
 */
void USB_ProcessCommands(void)
{
    static uint8_t cmdBuffer[USB_RX_BUFFER_SIZE];
    static uint32_t cmdIndex = 0;
    
    /* Check if data available */
    /* In actual implementation, check USB RX buffer */
    
    /* Process commands */
    /* Command format: [CMD][DATA...] */
    /* Example: [0x01][0x02] = Set sample rate to 500 SPS */
    
    if(cmdIndex > 0)
    {
        uint8_t cmd = cmdBuffer[0];
        
        switch(cmd)
        {
            case USB_CMD_SET_SAMPLE_RATE:
                if(cmdIndex >= 2)
                {
                    uint32_t rate;
                    switch(cmdBuffer[1])
                    {
                        case 0: rate = SAMPLE_RATE_250; break;
                        case 1: rate = SAMPLE_RATE_500; break;
                        case 2: rate = SAMPLE_RATE_1000; break;
                        default: rate = DEFAULT_SAMPLE_RATE; break;
                    }
                    SetSampleRate(rate);
                    cmdIndex = 0;
                }
                break;
                
            case USB_CMD_GET_SAMPLE_RATE:
                /* Send current sample rate */
                cmdIndex = 0;
                break;
                
            case USB_CMD_START_ACQUISITION:
                StartAcquisition();
                cmdIndex = 0;
                break;
                
            case USB_CMD_STOP_ACQUISITION:
                StopAcquisition();
                cmdIndex = 0;
                break;
                
            case USB_CMD_GET_STATUS:
                /* Send system status */
                cmdIndex = 0;
                break;
                
            default:
                /* Unknown command */
                g_systemStatus.errorCount++;
                cmdIndex = 0;
                break;
        }
    }
}

/* ============================================================================
 *                         INTERRUPT HANDLERS
 * ============================================================================ */

/**
 * @brief Timer0A Interrupt Handler
 * 
 * Called at the configured sample rate to trigger ADC conversion
 */
void Timer0AIntHandler(void)
{
    /* Clear timer interrupt */
    TimerIntClear(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
    
    if(g_isAcquiring)
    {
        /* Trigger ADC data ready flag */
        g_dataReadyFlag = true;
        g_systemStatus.sampleCount++;
    }
}

/**
 * @brief GPIO Port C Interrupt Handler (DRDY from ADS1278)
 */
void GPIOC0IntHandler(void)
{
    /* Clear GPIO interrupt */
    GPIOIntClear(ADS1278_DRDY_PORT, ADS1278_DRDY_PIN);
    
    if(g_isAcquiring)
    {
        /* Data ready from ADS1278 */
        g_dataReadyFlag = true;
    }
}

/* ============================================================================
 *                         MAIN FUNCTION
 * ============================================================================ */

int main(void)
{
    /* Initialize system */
    ClockConfig();
    GPIOConfig();
    SPIConfig();
    
    /* Initialize ADS1278 */
    ADS1278_Init();
    
    /* Configure timer with default sample rate */
    TimerConfig(DEFAULT_SAMPLE_RATE);
    
    /* Initialize system status */
    g_systemStatus.currentSampleRate = DEFAULT_SAMPLE_RATE;
    g_systemStatus.isAcquiring = false;
    g_systemStatus.usbConnected = false;
    g_systemStatus.sampleCount = 0;
    g_systemStatus.errorCount = 0;
    
    /* Configure USB */
    USBConfig();
    
    /* Configure and enable interrupts */
    InterruptConfig();
    
    /* Initialize USB stack */
    /* Note: Actual USB initialization code depends on SDK version */
    
    /* Send startup message */
    USB_SendString("MSP432E4 ADS1278 USB CDC Firmware Ready\r\n");
    
    /* Main loop */
    while(1)
    {
        /* Process USB commands */
        USB_ProcessCommands();
        
        /* Check for ADC data ready */
        if(g_dataReadyFlag && g_isAcquiring)
        {
            g_dataReadyFlag = false;
            
            /* Read ADC data */
            if(ADS1278_ReadData(g_adcData.channelData))
            {
                g_adcData.dataReady = true;
                g_adcData.timestamp = g_systemStatus.sampleCount;
                
                /* Format and send data over USB */
                /* Data format: [Header][Channel1][Channel2]...[Channel8][CRC] */
                
                /* In actual implementation, pack data efficiently */
            }
            else
            {
                g_systemStatus.errorCount++;
            }
        }
        
        /* Other background tasks can be added here */
    }
}
