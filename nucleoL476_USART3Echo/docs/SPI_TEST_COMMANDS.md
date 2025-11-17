# SPI Test Commands for Nucleo-L476RG

## Hardware Configuration

The SPI1 peripheral is configured with the following pins:

| Function | Pin  | Arduino Header |
|----------|------|----------------|
| SCK      | PA5  | D13            |
| MISO     | PA6  | D12            |
| MOSI     | PA7  | D11            |
| CS       | PB6  | D10            |

## Available SPI Shell Commands

### 1. SPI Loopback Test
Tests SPI communication by sending data and verifying received data matches.

**Hardware Setup for Loopback:**
- Connect PA7 (MOSI/D11) to PA6 (MISO/D12) with a jumper wire

**Command:**
```
spi test
```

**Expected Output:**
```
Running SPI loopback test...
Note: For loopback, connect PA7 (MOSI) to PA6 (MISO)
SPI test PASSED!
```

### 2. SPI Send
Sends data over SPI without reading back data.

**Command:**
```
spi send <hex_byte1> [hex_byte2] [hex_byte3] ...
```

**Examples:**
```
spi send 0x01
spi send 0x01 0x02 0x03
spi send 0xAA 0xBB 0xCC 0xDD
```

### 3. SPI Transfer
Sends data over SPI and reads back the received data simultaneously.

**Command:**
```
spi transfer <hex_byte1> [hex_byte2] [hex_byte3] ...
```

**Examples:**
```
spi transfer 0x01
spi transfer 0x01 0x02 0x03 0x04
spi transfer 0xAA 0xBB 0xCC 0xDD
```

**Example Output:**
```
Transferring 4 bytes over SPI...
Transfer successful
Sent:     0x01 0x02 0x03 0x04
Received: 0x01 0x02 0x03 0x04
```

## Testing with External SPI Devices

### Example: SPI Flash Memory
If you connect an SPI flash memory chip:

1. **Read Status Register (typical command):**
   ```
   spi transfer 0x05 0x00
   ```

2. **Read JEDEC ID (typical command):**
   ```
   spi transfer 0x9F 0x00 0x00 0x00
   ```

### Example: SPI ADC/DAC
Send configuration or read conversion results:
```
spi transfer 0x40 0x80
```

## SPI Configuration Details

- **Mode:** Master
- **Clock Speed:** 1 MHz (adjustable in spiHandler.c)
- **Data Format:** MSB first, 8-bit words
- **CS Control:** GPIO-based (PB6) - Hardware SS is disabled
  - **Important:** `CONFIG_SPI_STM32_USE_HW_SS=n` must be set in prj.conf

## Troubleshooting

### 1. SPI initialization fails:
   - Check that SPI1 is enabled in device tree overlay
   - Verify pin configuration matches your board
   - Look for error messages during boot

### 2. No activity on SPI pins (checked with logic analyzer):
   - **Verify logging is enabled**: Check that you see SPI debug messages
   - **Check console output**: Did the command return an error?
   - **Run diagnostic**: Use `spi info` to verify configuration
   - **Test simple send**: Try `spi send 0xAA` and capture with logic analyzer
   - **Expected behavior**: You should see:
     - CS (PB6) go LOW
     - CLK (PA5) toggling 8 times
     - MOSI (PA7) showing the data pattern
     - CS (PB6) go HIGH again

### 3. Loopback test fails:
   - Ensure MOSI (PA7) and MISO (PA6) are connected with a jumper wire
   - Check for loose connections
   - Verify ground is common
   - If you see activity on CLK and MOSI, the SPI is working!

### 4. No response from external device:
   - Check CS (PB6) connection
   - Verify device power supply
   - Check SPI mode compatibility (CPOL/CPHA)
   - Verify clock speed is within device limits (currently 1 MHz)

### 5. Debugging with logs:
The firmware includes debug logging. Enable it in `prj.conf`:
```
CONFIG_LOG=y
CONFIG_SPI_LOG_LEVEL_DBG=y
```

When you run `spi send 0xAA`, you should see:
```
[spi_handler] spi_write: sending 1 bytes
[spi_handler] spi_write: returned 0
```

If the return value is non-zero, there's an error in the SPI driver.

## Building and Flashing

```bash
# Clean build
west build -p -b nucleo_l476rg

# Flash to board
west flash

# Open serial terminal
# Connect to the UART console to access the shell
```

## Pin Mapping Reference

```
Nucleo-L476RG Arduino Connector:
CN7 Pin 1  (PA5/D13) - SPI SCK
CN7 Pin 2  (PA6/D12) - SPI MISO
CN7 Pin 3  (PA7/D11) - SPI MOSI
CN5 Pin 3  (PB6/D10) - SPI CS
```
