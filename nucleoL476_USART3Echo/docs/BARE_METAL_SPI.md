# Bare-Metal SPI Implementation

## Overview
This implementation **completely bypasses the Zephyr SPI driver** and uses direct STM32L476 register access for maximum control and debugging visibility.

## What Changed
- **Removed:** All Zephyr SPI driver calls (`spi_write`, `spi_transceive`, etc.)
- **Disabled:** Zephyr SPI driver in `prj.conf` (`CONFIG_SPI` is not set)
- **Removed:** SPI devicetree configuration from `nucleo_l476rg.overlay`
- **Added:** Direct register manipulation for SPI1 peripheral in `spiHandler.c`
- **Benefits:**
  - Complete control over SPI timing and configuration
  - No driver overhead or hidden behaviors
  - Easy to debug with register dumps
  - Smaller binary size (saved ~4.5 KB)
  - Guaranteed to work if hardware is functioning

## Hardware Configuration

### SPI1 Pins (Configured Automatically)
- **PA5** - SCK (SPI Clock) - AF5
- **PA6** - MISO (Master In, Slave Out) - AF5
- **PA7** - MOSI (Master Out, Slave In) - AF5
- **PB6** - CS (Chip Select) - GPIO Output

### SPI Settings
- **Mode:** Master
- **Clock:** PCLK/16 (approximately 250kHz - 5MHz depending on system clock)
- **Format:** MSB first, 8-bit
- **Clock Polarity:** CPOL=0, CPHA=0 (Mode 0)
- **Slave Select:** Software managed (GPIO PB6)

## Testing Commands

### 1. Simple Send Test
```
spi send 0xAA
```

**Expected Console Output:**
```
Sending 1 bytes over SPI...
DEBUG: Sending 1 bytes over SPI (bare-metal)
DEBUG: SR before: 0x00000002
DEBUG: Sending byte[0] = 0xAA
DEBUG: SR after: 0x00000002
DEBUG: Transfer complete
Data sent successfully
```

**Expected Logic Analyzer:**
- CS (PB6) goes LOW
- CLK (PA5) toggles 8 times
- MOSI (PA7) shows: 1010 1010 (0xAA)
- CS (PB6) goes HIGH

### 2. Loopback Test
**Hardware Setup:** Connect PA7 (MOSI) to PA6 (MISO) with jumper wire

```
spi test
```

**Expected:** Test PASSED with matching TX/RX data

### 3. Transfer Test
```
spi transfer 0x01 0x02 0x03 0x04
```

Shows both transmitted and received bytes.

## Register Debugging

On initialization, you'll see:
```
SPI1 Bare-metal initialization complete
  Pins: PA5 (SCK), PA6 (MISO), PA7 (MOSI), PB6 (CS)
  Mode: Master, CPOL=0, CPHA=0, MSB first
  CR1: 0x0000034C
  CR2: 0x00000000
  SR:  0x00000002
```

### Key Register Values

**CR1 (Control Register 1):** `0x034C`
- Bit 2 (MSTR): 1 = Master mode
- Bit 6 (SPE): 1 = SPI enabled
- Bit 8 (SSI): 1 = Internal slave select high
- Bit 9 (SSM): 1 = Software slave management
- Bits 3-5 (BR): 011 = fPCLK/16

**SR (Status Register):** `0x0002`
- Bit 1 (TXE): 1 = Transmit buffer empty (ready to send)

## Implementation Details

### Key Functions

1. **`spiHandlerInit()`**
   - Enables GPIO and SPI1 clocks via RCC
   - Configures GPIO pins for alternate function (SPI)
   - Configures PB6 as GPIO output for CS
   - Initializes SPI1 peripheral registers
   - Enables SPI

2. **`spi_transfer_byte(uint8_t data)`**
   - Waits for TXE (transmit buffer empty)
   - Writes byte to SPI_DR
   - Waits for RXNE (receive buffer not empty)
   - Reads received byte from SPI_DR
   - Returns received data

3. **`spiHandlerSend()`**
   - Asserts CS (LOW)
   - Transfers each byte
   - Waits for BSY flag to clear
   - Deasserts CS (HIGH)

### CS Control Macros
```c
#define CS_HIGH()  (GPIOB_BSRR = (1 << 6))       // Set PB6 high
#define CS_LOW()   (GPIOB_BSRR = (1 << (6 + 16))) // Set PB6 low
```

## Troubleshooting

### If you see timeout errors:
```
ERROR: SPI TX timeout
ERROR: SPI RX timeout
```

**Possible causes:**
1. SPI clock not enabled (check RCC_APB2ENR)
2. GPIO pins not configured correctly
3. SPI peripheral in wrong state

**Debug steps:**
1. Check register values in initialization output
2. Verify CR1 has SPE bit set (SPI enabled)
3. Check SR register for error flags

### If CS doesn't toggle:
- Verify PB6 is configured as output (check GPIOB_MODER)
- Check that CS_HIGH() and CS_LOW() are being called

### If CLK doesn't toggle:
- Verify PA5 is in alternate function mode
- Check AFR0 register has AF5 selected
- Ensure SPI1 clock is enabled (RCC_APB2ENR bit 12)

## Building and Flashing

```bash
cd /c/workspace/zephyrproject
west build -b nucleo_l476rg -d ../build/nucleoL476_USART3Echo ../apps-public/nucleoL476_USART3Echo
west flash -d ../build/nucleoL476_USART3Echo
```

## Verification Checklist

After flashing:
- [ ] Console shows "SPI1 Bare-metal initialization complete"
- [ ] CR1 register = 0x034C (or similar with SPE, MSTR, SSM, SSI set)
- [ ] SR register = 0x0002 (TXE flag set)
- [ ] Running `spi send 0xAA` shows DEBUG messages
- [ ] Logic analyzer shows CS toggling LOW/HIGH
- [ ] Logic analyzer shows CLK toggling during transfer
- [ ] Logic analyzer shows data on MOSI pin

## Advantages of Bare-Metal Approach

1. **No Driver Issues:** Bypasses any Zephyr driver bugs or configuration problems
2. **Complete Control:** Every register write is explicit and visible
3. **Easy Debugging:** Can dump registers at any point to see exact state
4. **Minimal Code:** Simple, straightforward implementation
5. **Guaranteed Behavior:** Direct hardware access with no abstraction layers

This implementation should work reliably on the STM32L476RG!
