/**
 * @file usb_device_config.h
 * @brief USB Device Configuration for MSP432E401Y CDC
 * 
 * This file contains the USB device descriptors and configuration
 * for the CDC (Communications Device Class) interface.
 */

#ifndef USB_DEVICE_CONFIG_H
#define USB_DEVICE_CONFIG_H

#include <stdint.h>
#include "usblib.h"
#include "usbcdc.h"

/* ============================================================================
 *                         USB DESCRIPTOR DEFINITIONS
 * ============================================================================ */

/* Vendor ID - Texas Instruments */
#define USB_VID_TI    0x1B3F

/* Product ID - Custom CDC Device */
#define USB_PID_CDC   0x2008

/* Device Release Number (BCD) */
#define USB_DEVICE_VERSION  0x0100

/* Manufacturer String Index */
#define MANUFACTURER_STRING_IDX   1

/* Product String Index */
#define PRODUCT_STRING_IDX        2

/* Serial Number String Index */
#define SERIAL_NUMBER_STRING_IDX  3

/* ============================================================================
 *                         STRING DESCRIPTORS
 * ============================================================================ */

/* Language ID Descriptor (US English) */
static const uint8_t g_pui8LangDescriptor[] =
{
    4,                            /* Size of language descriptor */
    USB_DTYPE_STRING,             /* String descriptor type */
    USB_LANG_ENGLISH_US           /* English (United States) */
};

/* Manufacturer String Descriptor */
static const uint8_t g_pui8ManufacturerString[] =
{
    2 + (17 * 2),                 /* Length: 2 + 17 chars * 2 bytes/char */
    USB_DTYPE_STRING,             /* String descriptor type */
    'T', 0, 'e', 0, 'x', 0, 'a', 0, 's', 0, ' ', 0,
    'I', 0, 'n', 0, 's', 0, 't', 0, 'r', 0, 'u', 0, 'm', 0,
    'e', 0, 'n', 0, 't', 0, 's', 0
};

/* Product String Descriptor */
static const uint8_t g_pui8ProductString[] =
{
    2 + (22 * 2),                 /* Length: 2 + 22 chars * 2 bytes/char */
    USB_DTYPE_STRING,             /* String descriptor type */
    'M', 0, 'S', 0, 'P', 0, '4', 0, '3', 0, '2', 0, 'E', 0, '4', 0,
    ' ', 0, 'A', 0, 'D', 0, 'S', 0, '1', 0, '2', 0, '7', 0,
    '8', 0, ' ', 0, 'C', 0, 'D', 0, 'C', 0
};

/* Serial Number String Descriptor */
static const uint8_t g_pui8SerialNumberString[] =
{
    2 + (12 * 2),                 /* Length: 2 + 12 chars * 2 bytes/char */
    USB_DTYPE_STRING,             /* String descriptor type */
    '0', 0, '0', 0, '0', 0, '0', 0, '0', 0, '0', 0,
    '0', 0, '0', 0, '0', 0, '0', 0, '0', 0, '1', 0
};

/* String Descriptors Array */
static const uint8_t * const g_ppui8StringDescriptors[] =
{
    g_pui8LangDescriptor,         /* Index 0: Language ID */
    g_pui8ManufacturerString,     /* Index 1: Manufacturer */
    g_pui8ProductString,          /* Index 2: Product */
    g_pui8SerialNumberString      /* Index 3: Serial Number */
};

#define NUM_STRING_DESCRIPTORS    (sizeof(g_ppui8StringDescriptors) / sizeof(uint8_t *))

/* ============================================================================
 *                         CDC CONFIGURATION
 * ============================================================================ */

/* CDC Interface Numbers */
#define CDC_INTERFACE_COMM    0   /* Communication Interface */
#define CDC_INTERFACE_DATA    1   /* Data Interface */

/* Endpoint Addresses */
#define CDC_IN_ENDPOINT       (USB_EP_1 | USB_EP_DEV_IN)
#define CDC_OUT_ENDPOINT      (USB_EP_1 | USB_EP_DEV_OUT)
#define CDC_INT_ENDPOINT      (USB_EP_2 | USB_EP_DEV_IN)

/* Endpoint Sizes */
#define CDC_IN_FIFO_SIZE      64
#define CDC_OUT_FIFO_SIZE     64
#define CDC_INT_FIFO_SIZE     16

/* Buffer Sizes */
#define CDC_RX_BUFFER_SIZE    512
#define CDC_TX_BUFFER_SIZE    512

/* ============================================================================
 *                         DEVICE DESCRIPTOR
 * ============================================================================ */

static const uint8_t g_pui8DeviceDescriptor[] =
{
    18,                             /* Size of device descriptor */
    USB_DTYPE_DEVICE,               /* Device descriptor type */
    USBShort(USB_BCD_USB_VER_2_0),  /* USB 2.0 */
    USB_CLASS_CDC,                  /* CDC class code */
    0,                              /* Subclass code (0 for CDC) */
    0,                              /* Protocol code (0 for CDC) */
    64,                             /* Max packet size for EP0 */
    USBShort(USB_VID_TI),           /* Vendor ID */
    USBShort(USB_PID_CDC),          /* Product ID */
    USBShort(USB_DEVICE_VERSION),   /* Device version */
    MANUFACTURER_STRING_IDX,        /* Manufacturer string index */
    PRODUCT_STRING_IDX,             /* Product string index */
    SERIAL_NUMBER_STRING_IDX,       /* Serial number string index */
    1                               /* Number of configurations */
};

/* ============================================================================
 *                         CONFIGURATION DESCRIPTOR
 * ============================================================================ */

static const uint8_t g_pui8ConfigDescriptor[] =
{
    /* Configuration Descriptor Header */
    9,                              /* Size of configuration descriptor */
    USB_DTYPE_CONFIGURATION,        /* Configuration descriptor type */
    USBShort(67),                   /* Total length (will be updated) */
    2,                              /* Number of interfaces */
    1,                              /* Configuration value */
    0,                              /* Configuration string index */
    USB_CONF_ATTR_SELF_PWR,         /* Attributes (self-powered) */
    250,                            /* Max power (500mA) */

    /* Communication Class Interface Descriptor */
    9,                              /* Size of interface descriptor */
    USB_DTYPE_INTERFACE,            /* Interface descriptor type */
    CDC_INTERFACE_COMM,             /* Interface number */
    0,                              /* Alternate setting */
    1,                              /* Number of endpoints */
    USB_CLASS_CDC,                  /* Interface class (CDC) */
    USB_CDC_SUBCLASS_ACM,           /* Interface subclass (Abstract Control Model) */
    USB_CDC_PROTOCOL_V25TER,        /* Interface protocol (V.25ter) */
    0,                              /* Interface string index */

    /* CDC Functional Descriptor - Header */
    5,                              /* Size of functional descriptor */
    USB_CS_INTERFACE,               /* CS_INTERFACE descriptor type */
    USB_CDC_FD_TYPE_HEADER,         /* Header functional descriptor */
    USBShort(USB_BCD_CDC_SPEC_1_1), /* CDC specification version */

    /* CDC Functional Descriptor - Call Management */
    5,                              /* Size of functional descriptor */
    USB_CS_INTERFACE,               /* CS_INTERFACE descriptor type */
    USB_CDC_FD_TYPE_CALL_MANAGEMENT, /* Call management functional descriptor */
    0,                              /* Capabilities */
    CDC_INTERFACE_DATA,             /* Data class interface number */

    /* CDC Functional Descriptor - ACM */
    4,                              /* Size of functional descriptor */
    USB_CS_INTERFACE,               /* CS_INTERFACE descriptor type */
    USB_CDC_FD_TYPE_ABSTRACT_CTL_MGMT, /* ACM functional descriptor */
    2,                              /* Capabilities (supports SetLineCoding, etc.) */

    /* CDC Functional Descriptor - Union */
    5,                              /* Size of functional descriptor */
    USB_CS_INTERFACE,               /* CS_INTERFACE descriptor type */
    USB_CDC_FD_TYPE_UNION,          /* Union functional descriptor */
    CDC_INTERFACE_COMM,             /* Master interface (communication) */
    CDC_INTERFACE_DATA,             /* Slave interface (data) */

    /* Communication Class Interrupt Endpoint Descriptor */
    7,                              /* Size of endpoint descriptor */
    USB_DTYPE_ENDPOINT,             /* Endpoint descriptor type */
    CDC_INT_ENDPOINT,               /* Endpoint address */
    USB_EP_INT,                     /* Endpoint type (interrupt) */
    USBShort(CDC_INT_FIFO_SIZE),    /* Max packet size */
    10,                             /* Polling interval (ms) */

    /* Data Class Interface Descriptor */
    9,                              /* Size of interface descriptor */
    USB_DTYPE_INTERFACE,            /* Interface descriptor type */
    CDC_INTERFACE_DATA,             /* Interface number */
    0,                              /* Alternate setting */
    2,                              /* Number of endpoints */
    USB_CLASS_CDC_DATA,             /* Interface class (CDC Data) */
    0,                              /* Interface subclass */
    0,                              /* Interface protocol */
    0,                              /* Interface string index */

    /* Data Class Bulk OUT Endpoint Descriptor */
    7,                              /* Size of endpoint descriptor */
    USB_DTYPE_ENDPOINT,             /* Endpoint descriptor type */
    CDC_OUT_ENDPOINT,               /* Endpoint address */
    USB_EP_BULK,                    /* Endpoint type (bulk) */
    USBShort(CDC_OUT_FIFO_SIZE),    /* Max packet size */
    0,                              /* Polling interval (ignored for bulk) */

    /* Data Class Bulk IN Endpoint Descriptor */
    7,                              /* Size of endpoint descriptor */
    USB_DTYPE_ENDPOINT,             /* Endpoint descriptor type */
    CDC_IN_ENDPOINT,                /* Endpoint address */
    USB_EP_BULK,                    /* Endpoint type (bulk) */
    USBShort(CDC_IN_FIFO_SIZE),     /* Max packet size */
    0                               /* Polling interval (ignored for bulk) */
};

/* ============================================================================
 *                         USB INITIALIZATION STRUCTURE
 * ============================================================================ */

/* CDC Device Information Structure */
tCDCSerInstance g_sCDCInstance;

/* USB Device Callbacks */
extern const tUSBDCDCDeviceCallbacks g_sCDCCallbacks;

#endif /* USB_DEVICE_CONFIG_H */
