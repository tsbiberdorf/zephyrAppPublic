# Building, Flashing, and Debugging Guide

This guide explains how to build, flash, and debug the Nucleo-L476RG USART3 Echo application using VSCode tasks and JLink debugging.

## Prerequisites

- STM32 Nucleo-L476RG development board
- SEGGER JLink debugger (or compatible JLink OB firmware)
- Zephyr RTOS environment set up
- VSCode with Cortex-Debug extension installed

## Building the Application

### Using VSCode Tasks

The project includes several VSCode tasks for building:

#### 1. Standard Build
Press `Ctrl+Shift+B` or run the "Build" task:
- Builds the application using the existing build directory
- Uses Ninja build system
- Activates the Python virtual environment automatically

#### 2. Clean Build
Run the "Clean Build" task:
- Performs a pristine build (removes all previous build artifacts)
- Useful when switching configurations or troubleshooting build issues

#### 3. Debug Build
Run the "Debug Build" task:
- Builds with debug symbols and optimizations disabled
- Used automatically when launching debug configurations
- Enables better debugging experience with full symbols

### Command Line Build

You can also build from the command line:

```bash
# Navigate to the Zephyr project directory
cd zephyrproject

# Standard build
west build -b nucleo_l476rg -d ../build/nucleoL476_USART3Echo ../apps-public/nucleoL476_USART3Echo -- -GNinja

# Clean build
west build -b nucleo_l476rg -d ../build/nucleoL476_USART3Echo --pristine ../apps-public/nucleoL476_USART3Echo -- -GNinja

# Debug build
west build -b nucleo_l476rg -d ../build/nucleoL476_USART3Echo ../apps-public/nucleoL476_USART3Echo -- -GNinja -DCMAKE_BUILD_TYPE=Debug
```

## Flashing the Application

### Using JLink (Recommended)

The project is configured to use JLink for flashing.

#### Flash via VSCode Task
Run the "Flash (J-Link)" task:
- Flashes the current build without rebuilding
- Uses the JLink command-line interface
- Automatically resets and starts the target

#### Build and Flash
Run the "Build and Flash" task:
- Builds the application first
- Then flashes using JLink
- Convenient for quick iterations

### JLink Flash Script

The flash operation uses a JLink script located at `.vscode/jlink_flash.jlink`:

```
r              # Reset target
h              # Halt CPU
loadfile ...   # Load hex file
r              # Reset again
g              # Start execution
q              # Quit
```

### Command Line Flash

You can also flash manually using JLink Commander:

```bash
JLink.exe -device STM32L476RG -if SWD -speed 4000 -autoconnect 1 -CommanderScript .vscode/jlink_flash.jlink
```

## Debugging with JLink

The project includes two main debug workflows:

### 1. Launch Configuration (Full Rebuild + Debug)

**Configuration Name**: "Debug Nucleo-L476RG (J-Link)"

This configuration:
- Runs the "Debug Build" task first (rebuilds with debug symbols)
- Flashes the new firmware
- Launches the debugger
- Stops at `main()` entry point
- Enables RTT (Real-Time Transfer) console output

**When to use**:
- After making code changes
- When you need to ensure the latest code is running
- For a clean debug session from reset

**How to use**:
1. Press `F5` or select "Run → Start Debugging"
2. Select "Debug Nucleo-L476RG (J-Link)" from the configuration dropdown
3. Wait for build and flash to complete
4. Debugger will stop at `main()`

### 2. Attach Configuration (No Rebuild)

**Configuration Name**: "Attach to Nucleo-L476RG (J-Link)"

This configuration:
- Does **not** rebuild or reflash
- Connects to an already-running target
- Halts the CPU at its current location
- Enables RTT console output

**When to use**:
- Target is already running with the correct firmware
- Quick debug attachment without waiting for rebuild
- Debugging runtime issues
- Faster iteration during debugging sessions

**How to use**:
1. Ensure your firmware is already flashed and running
2. Press `F5` or select "Run → Start Debugging"
3. Select "Attach to Nucleo-L476RG (J-Link)" from the configuration dropdown
4. Debugger will attach and halt at the current execution point

### Debug Features

Both debug configurations provide:

#### RTT Console
- Real-time bidirectional communication
- Lower overhead than UART
- Configured in the RTT output window
- Automatic address detection

#### SVD File Support
- Peripheral register viewing
- STM32L476RG peripheral definitions
- View/modify registers during debug

#### Breakpoints and Stepping
- Set breakpoints in source code
- Step through code (F10, F11)
- View call stack
- Inspect variables

### Debug Output

The debug configurations show different levels of output:

- **JLink**: `showDevDebugOutput: "raw"` - Full debug protocol output
- **OpenOCD**: `showDevDebugOutput: "none"` - Minimal output
- **ST-LINK**: `showDevDebugOutput: "none"` - Minimal output

## Alternative Debug Methods

The project also includes configurations for other debug adapters:

### OpenOCD (via ST-LINK)
- **Launch**: "Debug Nucleo-L476RG (OpenOCD)"
- **Attach**: "Attach to Nucleo-L476RG (OpenOCD)"
- Uses the onboard ST-LINK debugger
- No external hardware required

### ST-LINK Direct
- **Launch**: "Debug Nucleo-L476RG (ST-LINK)"
- Uses ST-LINK directly without OpenOCD
- Requires STM32CubeIDE or ST-LINK utilities

## Troubleshooting

### Build Fails
- Try running "Clean Build Directory" task first
- Check that Python virtual environment is activated
- Verify Zephyr SDK is properly installed

### Flash Fails
- Check JLink connection to target
- Verify correct device (STM32L476RG) is selected
- Ensure target has power
- Try reducing SWD speed (modify `-speed 4000` to `-speed 1000`)

### Debug Connection Fails
- Check JLink installation path in `launch.json`
- Verify JLink drivers are installed
- Ensure no other debugger is connected
- Try power cycling the target board

### RTT Not Working
- RTT requires the target to be running
- Check that RTT is initialized in firmware
- Verify RTT address detection (set to "auto")
- Enable RTT with `CONFIG_USE_SEGGER_RTT=y` in `prj.conf` if needed

## Build Output

The build output is located at:
```
workspace/build/nucleoL476_USART3Echo/zephyr/
├── zephyr.elf    # ELF file (used by debugger)
├── zephyr.hex    # HEX file (used for flashing)
├── zephyr.bin    # Binary file
└── zephyr.map    # Memory map
```

## Quick Reference

| Task | Shortcut | Purpose |
|------|----------|---------|
| Build | `Ctrl+Shift+B` | Standard build |
| Build and Flash | Task menu | Build then flash via JLink |
| Debug (Launch) | `F5` | Rebuild, flash, and debug |
| Debug (Attach) | `F5` → Select config | Attach to running target |
| Stop Debugging | `Shift+F5` | Stop debug session |
| Restart | `Ctrl+Shift+F5` | Restart debug session |

## Additional Resources

- [Zephyr Getting Started Guide](https://docs.zephyrproject.org/latest/getting_started/index.html)
- [SEGGER JLink Documentation](https://www.segger.com/products/debug-probes/j-link/)
- [VSCode Cortex-Debug Extension](https://marketplace.visualstudio.com/items?itemName=marus25.cortex-debug)
