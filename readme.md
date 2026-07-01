# MSP432E401Y ADS1278 USB CDC Firmware

Firmware for reading data from ADS1278 8-channel ADC and sending it over USB CDC to a PC application.

## Hardware Specifications

- **Controller**: MSP432E401Y
- **SDK**: MSP432E4 SDK V 4.20.0.12
- **ADC**: ADS1278 (8-channel, 24-bit delta-sigma ADC)
- **Interface**: USB CDC (Virtual COM Port)

## Features

- Reads data from all 8 channels of ADS1278
- Sends ADC data over USB CDC to PC
- Configurable sampling rates: 250, 500, or 1000 SPS
- Real-time control via USB commands
- System status monitoring

## Pin Configuration

### SPI (SSI0) - ADS1278 Interface
| Signal | Pin | Description |
|--------|-----|-------------|
| SSI0CLK | PA2 | SPI Clock |
| SSI0XDAT0 | PA3 | MISO (ADC Data Out) |
| SSI0XDAT1 | PA4 | MOSI (not used) |
| CS | PA5 | Chip Select (GPIO) |
| DRDY | PC0 | Data Ready (Interrupt) |

### USB
| Signal | Pin | Description |
|--------|-----|-------------|
| USBEPEN | PB0 | USB Enable |
| USBPFAULT | PB1 | USB Power Fault |

## Project Structure

```
/workspace
├── inc/
│   ├── main.h              # Main header with configurations and prototypes
│   └── usb_device_config.h # USB CDC descriptors and configuration
├── src/
│   ├── main.c              # Main application and initialization
│   ├── usb_device.c        # USB CDC implementation
│   └── ads1278.c           # ADS1278 ADC driver
├── startup/                # Startup files (to be added)
└── readme.md               # This file
```

## USB Communication Protocol

### Commands (PC → Device)

All commands are sent as binary packets:

| Command | Code | Data | Description |
|---------|------|------|-------------|
| SET_SAMPLE_RATE | 0x01 | [rate_index] | Set sampling rate |
| GET_SAMPLE_RATE | 0x02 | - | Get current sampling rate |
| START_ACQUISITION | 0x03 | - | Start data acquisition |
| STOP_ACQUISITION | 0x04 | - | Stop data acquisition |
| GET_STATUS | 0x05 | - | Get system status |

#### SET_SAMPLE_RATE Data Format
- `0` = 250 SPS
- `1` = 500 SPS
- `2` = 1000 SPS

Example: To set 500 SPS, send `[0x01, 0x01]`

### Responses (Device → PC)

Responses are sent as ASCII strings:
- `"OK: Sample rate changed\r\n"`
- `"Sample Rate: 500 SPS\r\n"`
- `"OK: Acquisition started\r\n"`
- `"OK: Acquisition stopped\r\n"`
- Status report with multiple lines

### ADC Data Format

When acquisition is running, ADC data is sent continuously:
- Header byte: `0xAA`
- 8 channels × 4 bytes (32-bit signed integers, little-endian)
- Optional CRC at end

Total: 1 + 32 = 33 bytes per sample set

## Build Instructions

### Prerequisites

1. Install Code Composer Studio (CCS) v10.x or later
2. Install MSP432E4 SDK V 4.20.0.12
3. Add this project to CCS workspace

### Build Steps

1. Open CCS and create a new project
2. Add source files from `src/` directory
3. Add header files from `inc/` directory
4. Configure project settings:
   - Target: MSP432E401Y
   - Compiler: ARM Compiler
   - Linker command file: Use MSP432E401Y linker script
5. Add required libraries:
   - `driverlib.lib`
   - `usblib.lib`
6. Build project (F7)

### Memory Configuration

The project requires the following memory regions (configure in linker script):
- FLASH: Starting at 0x00000000
- SRAM: Starting at 0x20000000

## Usage

### PC Application Integration

Your PC application should:

1. Open the virtual COM port created by the device
2. Send commands to configure the device
3. Start acquisition
4. Read streaming ADC data
5. Parse and plot the data

### Example Python Code

```python
import serial
import struct

# Open COM port
ser = serial.Serial('COM3', 115200, timeout=1)

# Set sample rate to 500 SPS
ser.write(bytes([0x01, 0x01]))
response = ser.readline()
print(response.decode())

# Start acquisition
ser.write(bytes([0x03]))
response = ser.readline()
print(response.decode())

# Read ADC data
while True:
    if ser.in_waiting >= 33:
        header = ser.read(1)
        if header == b'\xAA':
            data = ser.read(32)
            # Unpack 8 channels of 32-bit signed integers
            channels = struct.unpack('<8i', data)
            print(channels)
```

## Customization

### Changing Sampling Rates

To add more sampling rates:

1. Modify `main.h`:
   ```c
   #define SAMPLE_RATE_2000    2000
   ```

2. Update `ADS1278_SetDataRate()` in `ads1278.c`

3. Update command handler in `usb_device.c`

### Modifying Pin Assignments

Update the pin definitions in `main.h`:

```c
#define ADS1278_DRDY_PORT       GPIO_PORTC_BASE
#define ADS1278_DRDY_PIN        GPIO_PIN_0
#define ADS1278_SPI_GPIO        GPIO_PORTA_BASE
// ... etc
```

Then update `GPIOConfig()` in `main.c` accordingly.

## Troubleshooting

### USB Not Enumerating
- Check USB cable connection
- Verify USB pins are correctly configured
- Ensure external crystal is working (if used)

### No ADC Data
- Verify SPI connections to ADS1278
- Check DRDY signal with oscilloscope
- Ensure ADS1278 is powered correctly

### Incorrect Sampling Rate
- Verify timer configuration
- Check ADS1278 mode register settings
- Ensure clock configuration is correct

## Next Steps

This is a basic implementation. As you provide more requirements, we can add:

1. DMA support for efficient data transfer
2. Buffer management for high-speed sampling
3. Additional ADC configuration options
4. Data filtering/processing on-device
5. Multiple USB endpoints
6. Bootloader support
7. Configuration storage in flash

Please share any additional requirements or modifications you need!
