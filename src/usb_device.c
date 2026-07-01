/**
 * @file usb_device.c
 * @brief USB Device implementation for MSP432E401Y CDC
 * 
 * This file contains the USB device initialization and callback functions
 * for the CDC (Communications Device Class) interface.
 */

#include <stdint.h>
#include <stdbool.h>
#include "main.h"
#include "usb_device_config.h"

/* TI DriverLib includes */
#include "driverlib.h"
#include "usblib.h"
#include "usbcdc.h"
#include "device.h"

/* ============================================================================
 *                         GLOBAL VARIABLES
 * ============================================================================ */

/* USB Mode Configuration */
tUSBMode g_eUSBMode = USB_MODE_DEVICE;

/* CDC Device Instance */
tCDCSerInstance g_sCDCInstance;

/* Buffer for receiving data from USB */
static uint8_t g_pui8USBRxBuffer[CDC_RX_BUFFER_SIZE];

/* Buffer for transmitting data over USB */
static uint8_t g_pui8USBTxBuffer[CDC_TX_BUFFER_SIZE];

/* Current TX/RX state */
static volatile bool g_bRxPending = false;
static volatile bool g_bTxActive = false;

/* ============================================================================
 *                         USB CALLBACK FUNCTIONS
 * ============================================================================ */

/**
 * @brief Callback function for USB events
 * 
 * @param pvCBData Pointer to callback data (not used)
 * @param ui32EventType Type of USB event
 * @param ui32EventData Event-specific data
 * 
 * @return Returns 0 on success
 */
uint32_t USBEventCallback(void *pvCBData, uint32_t ui32EventType, 
                          uint32_t ui32EventData, void *pvEventData)
{
    switch(ui32EventType)
    {
        case USB_EVENT_CONNECTED:
            /* Host has connected to our device */
            g_usbConnected = true;
            g_systemStatus.usbConnected = true;
            break;
            
        case USB_EVENT_DISCONNECTED:
            /* Host has disconnected from our device */
            g_usbConnected = false;
            g_systemStatus.usbConnected = false;
            g_isAcquiring = false;
            break;
            
        case USB_EVENT_SUSPEND:
            /* Host has suspended the USB bus */
            break;
            
        case USB_EVENT_RESUME:
            /* Host has resumed the USB bus */
            break;
            
        case USB_EVENT_POWER_FAULT:
            /* Power fault detected */
            break;
            
        default:
            break;
    }
    
    return 0;
}

/**
 * @brief Callback function for receive events
 * 
 * Called when data is received from the USB host.
 * 
 * @param pvCBData Pointer to callback data
 * @param ui32EventType Event type
 * @param ui32EventData Event data (number of bytes received)
 * @param pvEventData Pointer to event data
 */
void USBRxCallback(void *pvCBData, uint32_t ui32EventType, 
                   uint32_t ui32EventData, void *pvEventData)
{
    switch(ui32EventType)
    {
        case USB_EVENT_DATA_RECEIVED:
            /* Data has been received */
            g_dataReadyFlag = true;
            break;
            
        default:
            break;
    }
}

/**
 * @brief Callback function for transmit events
 * 
 * Called when a transmit completes or when the TX buffer is ready.
 * 
 * @param pvCBData Pointer to callback data
 * @param ui32EventType Event type
 * @param ui32EventData Event data
 * @param pvEventData Pointer to event data
 */
void USBTxCallback(void *pvCBData, uint32_t ui32EventType, 
                   uint32_t ui32EventData, void *pvEventData)
{
    switch(ui32EventType)
    {
        case USB_EVENT_TX_COMPLETE:
            /* Transmission completed */
            g_usbTxReady = true;
            g_bTxActive = false;
            break;
            
        default:
            break;
    }
}

/**
 * @brief Callback for line coding changes
 * 
 * Called when the USB host changes the serial port parameters.
 * 
 * @param pvCBData Pointer to callback data
 * @param ui32State Line coding state
 * 
 * @return Returns 0 to accept the change, non-zero to reject
 */
uint32_t USBLineCodingCallback(void *pvCBData, tLineCoding *psState)
{
    /* We can optionally validate the line coding parameters here */
    /* For now, accept all changes */
    return 0;
}

/**
 * @brief Callback for control requests
 * 
 * Called when the USB host sends a control request.
 * 
 * @param pvCBData Pointer to callback data
 * @param ui32RequestType Request type
 * @param ui32Request Request code
 * @param ui32Value Request value
 * @param ui32Index Request index
 * 
 * @return Returns 0 if handled, non-zero if not handled
 */
uint32_t USBControlCallback(void *pvCBData, uint32_t ui32RequestType,
                            uint32_t ui32Request, uint32_t ui32Value,
                            uint32_t ui32Index)
{
    /* Handle any custom control requests here */
    return 0;
}

/* ============================================================================
 *                         USB DEVICE CALLBACKS STRUCTURE
 * ============================================================================ */

const tUSBDCDCDeviceCallbacks g_sCDCCallbacks =
{
    USBEventCallback,           /* pfnEventCallback */
    USBRxCallback,              /* pfnRxCallback */
    USBTxCallback,              /* pfnTxCallback */
    USBLineCodingCallback,      /* pfnLineCodingCallback */
    USBControlCallback          /* pfnControlCallback */
};

/* ============================================================================
 *                         USB INITIALIZATION
 * ============================================================================ */

/**
 * @brief Initialize USB CDC device
 * 
 * Configures and initializes the USB CDC device stack.
 */
void USB_Init(void)
{
    /* Configure USB instance */
    g_sCDCInstance.ui32USBBase = USB0_BASE;
    g_sCDCInstance.pfnEventCallback = USBEventCallback;
    g_sCDCInstance.pfnRxCallback = USBRxCallback;
    g_sCDCInstance.pfnTxCallback = USBTxCallback;
    g_sCDCInstance.pfnLineCodingCallback = USBLineCodingCallback;
    g_sCDCInstance.pfnControlCallback = USBControlCallback;
    
    /* Initialize the USB stack in device mode */
    USBStackModeSet(USB_MODE_DEVICE, NULL);
    
    /* Initialize the CDC device */
    USBCDCInit(&g_sCDCInstance, 
               (tUSBDCDCDevice *)&g_sCDCCallbacks,
               USBShort(USB_VID_TI),
               USBShort(USB_PID_CDC),
               g_ppui8StringDescriptors,
               NUM_STRING_DESCRIPTORS);
    
    /* Enable USB interrupts */
    IntEnable(INT_USB0);
}

/* ============================================================================
 *                         USB DATA TRANSFER FUNCTIONS
 * ============================================================================ */

/**
 * @brief Send data over USB CDC
 * 
 * @param pData Pointer to data buffer
 * @param ui32Length Number of bytes to send
 * 
 * @return Number of bytes sent, or 0 if error/busy
 */
uint32_t USB_SendData(const uint8_t *pData, uint32_t ui32Length)
{
    uint32_t ui32Sent = 0;
    
    if(g_usbConnected && !g_bTxActive && pData && (ui32Length > 0))
    {
        g_bTxActive = true;
        g_usbTxReady = false;
        
        /* Send data */
        ui32Sent = USBCDCSend(&g_sCDCInstance, pData, ui32Length);
        
        if(ui32Sent == 0)
        {
            g_bTxActive = false;
        }
    }
    
    return ui32Sent;
}

/**
 * @brief Send string over USB CDC
 * 
 * @param pcString Null-terminated string to send
 * 
 * @return Number of bytes sent
 */
uint32_t USB_SendString(const char *pcString)
{
    uint32_t ui32Len = 0;
    
    if(pcString)
    {
        /* Calculate string length */
        const char *p = pcString;
        while(*p++) ui32Len++;
        
        /* Send the string */
        return USB_SendData((const uint8_t *)pcString, ui32Len);
    }
    
    return 0;
}

/**
 * @brief Read data from USB CDC
 * 
 * @param pData Pointer to buffer to store received data
 * @param ui32MaxLen Maximum number of bytes to read
 * 
 * @return Number of bytes read
 */
uint32_t USB_ReadData(uint8_t *pData, uint32_t ui32MaxLen)
{
    uint32_t ui32Read = 0;
    
    if(pData && (ui32MaxLen > 0))
    {
        /* Read available data */
        ui32Read = USBCDCRecv(&g_sCDCInstance, pData, ui32MaxLen);
    }
    
    return ui32Read;
}

/**
 * @brief Check if USB is connected
 * 
 * @return true if USB is connected, false otherwise
 */
bool USB_IsConnected(void)
{
    return g_usbConnected;
}

/**
 * @brief Process USB commands
 * 
 * Reads and processes commands received from the USB host.
 */
void USB_ProcessCommands(void)
{
    static uint8_t g_pui8CmdBuffer[USB_RX_BUFFER_SIZE];
    static uint32_t g_ui32CmdIndex = 0;
    uint32_t ui32BytesRead;
    
    /* Read any available data */
    ui32BytesRead = USB_ReadData(g_pui8CmdBuffer + g_ui32CmdIndex, 
                                 USB_RX_BUFFER_SIZE - g_ui32CmdIndex);
    
    if(ui32BytesRead > 0)
    {
        g_ui32CmdIndex += ui32BytesRead;
        
        /* Process complete commands */
        if(g_ui32CmdIndex >= 2)
        {
            uint8_t ui8Cmd = g_pui8CmdBuffer[0];
            
            switch(ui8Cmd)
            {
                case USB_CMD_SET_SAMPLE_RATE:
                    if(g_ui32CmdIndex >= 2)
                    {
                        uint32_t ui32Rate;
                        
                        switch(g_pui8CmdBuffer[1])
                        {
                            case 0:
                                ui32Rate = SAMPLE_RATE_250;
                                break;
                            case 1:
                                ui32Rate = SAMPLE_RATE_500;
                                break;
                            case 2:
                                ui32Rate = SAMPLE_RATE_1000;
                                break;
                            default:
                                ui32Rate = DEFAULT_SAMPLE_RATE;
                                break;
                        }
                        
                        SetSampleRate(ui32Rate);
                        
                        /* Send acknowledgment */
                        USB_SendString("OK: Sample rate changed\r\n");
                        
                        /* Reset command buffer */
                        g_ui32CmdIndex = 0;
                    }
                    break;
                    
                case USB_CMD_GET_SAMPLE_RATE:
                    {
                        char acResponse[64];
                        uint32_t ui32Rate = GetSampleRate();
                        
                        /* Format response */
                        snprintf(acResponse, sizeof(acResponse), 
                                "Sample Rate: %lu SPS\r\n", ui32Rate);
                        
                        USB_SendString(acResponse);
                    }
                    g_ui32CmdIndex = 0;
                    break;
                    
                case USB_CMD_START_ACQUISITION:
                    StartAcquisition();
                    USB_SendString("OK: Acquisition started\r\n");
                    g_ui32CmdIndex = 0;
                    break;
                    
                case USB_CMD_STOP_ACQUISITION:
                    StopAcquisition();
                    USB_SendString("OK: Acquisition stopped\r\n");
                    g_ui32CmdIndex = 0;
                    break;
                    
                case USB_CMD_GET_STATUS:
                    {
                        char acResponse[128];
                        SystemStatus_t sStatus = GetSystemStatus();
                        
                        /* Format status response */
                        snprintf(acResponse, sizeof(acResponse),
                                "Status:\r\n"
                                "  Sample Rate: %lu SPS\r\n"
                                "  Acquiring: %s\r\n"
                                "  USB Connected: %s\r\n"
                                "  Samples: %lu\r\n"
                                "  Errors: %lu\r\n",
                                sStatus.currentSampleRate,
                                sStatus.isAcquiring ? "Yes" : "No",
                                sStatus.usbConnected ? "Yes" : "No",
                                sStatus.sampleCount,
                                sStatus.errorCount);
                        
                        USB_SendString(acResponse);
                    }
                    g_ui32CmdIndex = 0;
                    break;
                    
                default:
                    /* Unknown command */
                    USB_SendString("ERROR: Unknown command\r\n");
                    g_systemStatus.errorCount++;
                    g_ui32CmdIndex = 0;
                    break;
            }
        }
    }
}
