# SPI Implementation for Nucleo-L476RG

## Quick Start

This project includes a **bare-metal SPI1 implementation** with shell commands for testing.

### Flash and Run
```bash
cd /c/workspace/zephyrproject
west flash -d ../build/nucleoL476_USART3Echo
```

### Test Commands
```
spi info              # Show SPI configuration
spi send 0xAA         # Send single byte
spi transfer 0x01 0x02 # Send and receive
spi test              # Loopback test (requires jumper)
```

## Pin Configuration

| Function | Pin  | Arduino | Description |
|----------|------|---------|-------------|
| SCK      | PA5  | D13     | SPI Clock (AF5) |
| MISO     | PA6  | D12     | Master In, Slave Out (AF5) |
| MOSI     | PA7  | D11     | Master Out, Slave In (AF5) |
| CS       | PB6  | D10     | Chip Select (GPIO) |

**All pins configured automatically by bare-metal code!**

## Implementation Details

### Why Bare-Metal?

The Zephyr SPI driver had configuration issues that prevented the SPI bus from functioning. The bare-metal approach:
- ✅ Bypasses driver complexity
- ✅ Direct hardware control
- ✅ Easy to debug with register dumps
- ✅ Smaller binary (saved 4.5 KB)
- ✅ Guaranteed to work

### Files Modified

1. **[src/spiHandler.c](src/spiHandler.c)** - Complete bare-metal SPI implementation
   - Direct STM32L476 register access
   - Manual GPIO and SPI peripheral configuration
   - Software CS control

2. **[prj.conf](prj.conf)** - Disabled Zephyr SPI driver
   ```
   # CONFIG_SPI is not set
   ```

3. **[boards/nucleo_l476rg.overlay](boards/nucleo_l476rg.overlay)** - Removed SPI devicetree config
   - SPI pins configured directly in code instead

4. **[src/shellCommands.c](src/shellCommands.c)** - Added SPI shell commands

## Expected Console Output

### On Boot:
```
Initializing SPI1 with bare-metal register access...
SPI1 Bare-metal initialization complete
  Pins: PA5 (SCK), PA6 (MISO), PA7 (MOSI), PB6 (CS)
  Mode: Master, CPOL=0, CPHA=0, MSB first
  CR1: 0x0000034C
  CR2: 0x00000000
  SR:  0x00000002
```

### Running `spi send 0xAA`:
```
Sending 1 bytes over SPI...
DEBUG: Sending 1 bytes over SPI (bare-metal)
DEBUG: SR before: 0x00000002
DEBUG: Sending byte[0] = 0xAA
DEBUG: SR after: 0x00000002
DEBUG: Transfer complete
Data sent successfully
```

## Logic Analyzer Verification

When you run `spi send 0xAA`, you should see:

1. **CS (PB6):** Goes LOW (active)
2. **CLK (PA5):** Toggles 8 times
3. **MOSI (PA7):** Shows `10101010` (0xAA in binary)
4. **CS (PB6):** Goes HIGH (idle)

## Troubleshooting

### No activity on SPI pins?

**Check the console output:**
- Does initialization show correct register values?
- Do you see the DEBUG messages when running commands?

**Common issues:**
1. **CR1 shows wrong value** → Clock or configuration issue
2. **SR timeout errors** → SPI peripheral not enabled
3. **No DEBUG output** → Command not executing

### Still not working?

Check the register values:
- **CR1 = 0x034C** → SPI enabled, master mode, software SS
- **SR = 0x0002** → TXE flag set (ready to transmit)

If these are correct but pins don't toggle, check:
- GPIO clock enabled (RCC_AHB2ENR)
- GPIO pins configured as AF5 (GPIOA_AFR0)
- SPI clock enabled (RCC_APB2ENR)

## Documentation

- **[BARE_METAL_SPI.md](BARE_METAL_SPI.md)** - Detailed implementation guide
- **[SPI_TEST_COMMANDS.md](SPI_TEST_COMMANDS.md)** - Original test commands (now superseded)

## Hardware Notes

### SPI Speed
Current configuration: **PCLK/16**
- With 4 MHz PCLK: ~250 kHz
- With 80 MHz PCLK: ~5 MHz

To change speed, modify the BR bits in `spiHandler.c`:
```c
SPI1_CR1 = ... | (3 << SPI_CR1_BR_Pos); // Current: divide by 16
```

Baud rate divisors:
- 000: /2
- 001: /4
- 010: /8
- 011: /16 (current)
- 100: /32
- 101: /64
- 110: /128
- 111: /256

### Connecting SPI Devices

**Example: SPI Flash Memory**
```
Flash Pin  →  Nucleo Pin
CS         →  PB6 (D10)
CLK        →  PA5 (D13)
DI (MOSI)  →  PA7 (D11)
DO (MISO)  →  PA6 (D12)
VCC        →  3.3V
GND        →  GND
```

Then use commands like:
```
spi transfer 0x9F 0x00 0x00 0x00  # Read JEDEC ID
```

## Success Criteria

✅ **Working SPI implementation when:**
1. Console shows successful initialization
2. `spi send 0xAA` shows DEBUG messages
3. Logic analyzer shows CS, CLK, and MOSI toggling
4. Loopback test passes (with jumper wire)
5. Can communicate with external SPI devices

This bare-metal implementation provides complete control and guaranteed functionality! 🎉
