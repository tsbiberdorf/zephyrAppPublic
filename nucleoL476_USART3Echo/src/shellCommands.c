/*
 * Copyright (c) 2025
 * SPDX-License-Identifier: Apache-2.0
 */

#include "shellCommands.h"
#include "gpioHandler.h"
#include "spiHandler.h"
#include "w25q128.h"
#include <zephyr/shell/shell.h>
#include <stdlib.h>
#include "main.h"

/* Shell command: led on */
static int cmdLedOn(const struct shell *sh, size_t argc, char **argv)
{
	gpioHandlerSetMode(LED_MODE_ON);
	shell_print(sh, "LED set to ON");
	return 0;
}

/* Shell command: led off */
static int cmdLedOff(const struct shell *sh, size_t argc, char **argv)
{
	gpioHandlerSetMode(LED_MODE_OFF);
	shell_print(sh, "LED set to OFF");
	return 0;
}

/* Shell command: led flash [period_ms] */
static int cmdLedFlash(const struct shell *sh, size_t argc, char **argv)
{
	if (argc > 1) {
		int period = atoi(argv[1]);
		if (period < 100 || period > 10000) {
			shell_error(sh, "Period must be between 100 and 10000 ms");
			return -1;
		}
		gpioHandlerSetFlashPeriod(period);
	}

	gpioHandlerSetMode(LED_MODE_FLASHING);
	shell_print(sh, "LED set to FLASHING (period: %d ms)",
		    gpioHandlerGetFlashPeriod());
	return 0;
}

/* Shell command: led status */
static int cmdLedStatus(const struct shell *sh, size_t argc, char **argv)
{
	const char *modeStr;
	enum LedMode mode = gpioHandlerGetMode();

	switch (mode) {
	case LED_MODE_OFF:
		modeStr = "OFF";
		break;
	case LED_MODE_ON:
		modeStr = "ON";
		break;
	case LED_MODE_FLASHING:
		modeStr = "FLASHING";
		break;
	default:
		modeStr = "UNKNOWN";
		break;
	}

	shell_print(sh, "LED Mode: %s", modeStr);
	if (mode == LED_MODE_FLASHING) {
		shell_print(sh, "Flash Period: %d ms", gpioHandlerGetFlashPeriod());
	}

	return 0;
}

/* Register shell commands */
SHELL_STATIC_SUBCMD_SET_CREATE(ledCommands,
	SHELL_CMD(on, NULL, "Turn LED on", cmdLedOn),
	SHELL_CMD(off, NULL, "Turn LED off", cmdLedOff),
	SHELL_CMD(flash, NULL, "Set LED to flashing mode [period_ms]", cmdLedFlash),
	SHELL_CMD(status, NULL, "Show LED status", cmdLedStatus),
	SHELL_SUBCMD_SET_END
);

SHELL_CMD_REGISTER(led, &ledCommands, "LED control commands", NULL);

/* Shell command: version */
static int cmdVersion(const struct shell *sh, size_t argc, char **argv)
{
	shell_print(sh, "Version: %d.%d.%d.%d", MAJOR_VERSION, MINOR_VERSION, PATCH_VERSION, BUILD_VERSION);
	return 0;
}

SHELL_CMD_REGISTER(version, NULL, "Code Version", cmdVersion);

/* Shell command: spi test */
static int cmdSpiTest(const struct shell *sh, size_t argc, char **argv)
{
	int ret;

	shell_print(sh, "Running SPI loopback test...");
	shell_print(sh, "Note: For loopback, connect PA7 (MOSI) to PA6 (MISO)");

	ret = spiHandlerLoopbackTest();
	if (ret == 0) {
		shell_print(sh, "SPI test PASSED!");
	} else {
		shell_error(sh, "SPI test FAILED (error: %d)", ret);
	}

	return ret;
}

/* Shell command: spi send <hex bytes> */
static int cmdSpiSend(const struct shell *sh, size_t argc, char **argv)
{
	uint8_t tx_data[64];
	size_t len = 0;
	int ret;

	if (argc < 2) {
		shell_error(sh, "Usage: spi send <hex_byte1> [hex_byte2] ...");
		shell_print(sh, "Example: spi send 0x01 0x02 0x03");
		return -1;
	}

	/* Parse hex bytes */
	for (size_t i = 1; i < argc && len < sizeof(tx_data); i++) {
		tx_data[len++] = (uint8_t)strtol(argv[i], NULL, 16);
	}

	ret = spiHandlerSend(tx_data, len);
	if (ret != 0) {
		shell_error(sh, "SPI send failed (error: %d)", ret);
	}

	return ret;
}

/* Shell command: spi transfer <hex bytes> */
static int cmdSpiTransfer(const struct shell *sh, size_t argc, char **argv)
{
	uint8_t tx_data[64];
	uint8_t rx_data[64];
	size_t len = 0;
	int ret;

	if (argc < 2) {
		shell_error(sh, "Usage: spi transfer <hex_byte1> [hex_byte2] ...");
		shell_print(sh, "Example: spi transfer 0x01 0x02 0x03");
		return -1;
	}

	/* Parse hex bytes */
	for (size_t i = 1; i < argc && len < sizeof(tx_data); i++) {
		tx_data[len++] = (uint8_t)strtol(argv[i], NULL, 16);
	}

	memset(rx_data, 0, sizeof(rx_data));

	shell_print(sh, "Transferring %d bytes over SPI...", len);

	ret = spiHandlerTransfer(tx_data, rx_data, len);
	if (ret == 0) {
		shell_print(sh, "Transfer successful");
		shell_print(sh, "Sent:     ");
		for (size_t i = 0; i < len; i++) {
			shell_fprintf(sh, SHELL_NORMAL, "0x%02X ", tx_data[i]);
		}
		shell_print(sh, "");
		shell_print(sh, "Received: ");
		for (size_t i = 0; i < len; i++) {
			shell_fprintf(sh, SHELL_NORMAL, "0x%02X ", rx_data[i]);
		}
		shell_print(sh, "");
	} else {
		shell_error(sh, "SPI transfer failed (error: %d)", ret);
	}

	return ret;
}

/* Shell command: spi info */
static int cmdSpiInfo(const struct shell *sh, size_t argc, char **argv)
{
	shell_print(sh, "SPI1 Configuration:");
	shell_print(sh, "  Pins: PA5 (SCK), PA6 (MISO), PA7 (MOSI), PB6 (CS)");
	shell_print(sh, "  Frequency: 1 MHz");
	shell_print(sh, "  Mode: Master, MSB first, 8-bit");
	shell_print(sh, "");
	shell_print(sh, "Quick test: spi send 0xAA");
	return 0;
}

/* Register SPI shell commands */
SHELL_STATIC_SUBCMD_SET_CREATE(spiCommands,
	SHELL_CMD(info, NULL, "Show SPI configuration", cmdSpiInfo),
	SHELL_CMD(test, NULL, "Run SPI loopback test", cmdSpiTest),
	SHELL_CMD(send, NULL, "Send data over SPI: spi send 0x01 0x02...", cmdSpiSend),
	SHELL_CMD(transfer, NULL, "Transfer data over SPI: spi transfer 0x01 0x02...", cmdSpiTransfer),
	SHELL_SUBCMD_SET_END
);

SHELL_CMD_REGISTER(spi, &spiCommands, "SPI test commands", NULL);

/* ===== W25Q128 Flash Commands ===== */

/* Shell command: flash init */
static int cmdFlashInit(const struct shell *sh, size_t argc, char **argv)
{
	int ret = w25q128_init();
	if (ret == 0) {
		shell_print(sh, "W25Q128 flash initialized successfully");
	} else {
		shell_error(sh, "Flash initialization failed: %d", ret);
	}
	return ret;
}

/* Shell command: flash id */
static int cmdFlashId(const struct shell *sh, size_t argc, char **argv)
{
	uint8_t manufacturer;
	uint16_t device_id;
	int ret;

	ret = w25q128_read_jedec_id(&manufacturer, &device_id);
	if (ret == 0) {
		shell_print(sh, "Manufacturer ID: 0x%02X", manufacturer);
		shell_print(sh, "Device ID: 0x%04X", device_id);

		if (manufacturer == W25Q128_JEDEC_MANUFACTURER) {
			shell_print(sh, "Manufacturer: Winbond");
		}
		if (device_id == W25Q128_JEDEC_DEVICE_ID) {
			shell_print(sh, "Device: W25Q128 (16MB)");
		}
	} else {
		shell_error(sh, "Failed to read JEDEC ID: %d", ret);
	}
	return ret;
}

/* Shell command: flash status */
static int cmdFlashStatus(const struct shell *sh, size_t argc, char **argv)
{
	int status = w25q128_read_status();

	if (status < 0) {
		shell_error(sh, "Failed to read status: %d", status);
		return status;
	}

	shell_print(sh, "Status Register: 0x%02X", status);
	shell_print(sh, "  BUSY: %s", (status & W25Q128_STATUS_BUSY) ? "Yes" : "No");
	shell_print(sh, "  WEL:  %s", (status & W25Q128_STATUS_WEL) ? "Enabled" : "Disabled");
	shell_print(sh, "  BP:   %d", (status >> 2) & 0x07);

	return 0;
}

/* Shell command: flash read <addr> <len> */
static int cmdFlashRead(const struct shell *sh, size_t argc, char **argv)
{
	uint32_t addr;
	size_t len;
	uint8_t buf[256];
	int ret;

	if (argc < 3) {
		shell_error(sh, "Usage: flash read <addr> <len>");
		shell_print(sh, "Example: flash read 0x0 16");
		return -1;
	}

	addr = strtoul(argv[1], NULL, 0);
	len = strtoul(argv[2], NULL, 0);

	if (len > sizeof(buf)) {
		len = sizeof(buf);
		shell_print(sh, "Limiting read to %u bytes", len);
	}

	shell_print(sh, "Reading %u bytes from address 0x%06X...", len, addr);

	ret = w25q128_read(addr, buf, len);
	if (ret == 0) {
		shell_print(sh, "Data:");
		for (size_t i = 0; i < len; i++) {
			if (i % 16 == 0) {
				shell_fprintf(sh, SHELL_NORMAL, "\n%06X: ", addr + i);
			}
			shell_fprintf(sh, SHELL_NORMAL, "%02X ", buf[i]);
		}
		shell_fprintf(sh, SHELL_NORMAL, "\n");
	} else {
		shell_error(sh, "Read failed: %d", ret);
	}

	return ret;
}

/* Shell command: flash write <addr> <data bytes...> */
static int cmdFlashWrite(const struct shell *sh, size_t argc, char **argv)
{
	uint32_t addr;
	uint8_t buf[256];
	size_t len = 0;
	int ret;

	if (argc < 3) {
		shell_error(sh, "Usage: flash write <addr> <hex_byte1> [hex_byte2] ...");
		shell_print(sh, "Example: flash write 0x0 0x01 0x02 0x03");
		return -1;
	}

	addr = strtoul(argv[1], NULL, 0);

	/* Parse hex bytes */
	for (size_t i = 2; i < argc && len < sizeof(buf); i++) {
		buf[len++] = (uint8_t)strtoul(argv[i], NULL, 16);
	}

	shell_print(sh, "Writing %u bytes to address 0x%06X...", len, addr);

	ret = w25q128_page_program(addr, buf, len);
	if (ret == 0) {
		shell_print(sh, "Write successful");
	} else {
		shell_error(sh, "Write failed: %d", ret);
	}

	return ret;
}

/* Shell command: flash erase <addr> */
static int cmdFlashErase(const struct shell *sh, size_t argc, char **argv)
{
	uint32_t addr;
	int ret;

	if (argc < 2) {
		shell_error(sh, "Usage: flash erase <addr>");
		shell_print(sh, "Example: flash erase 0x0  (erases 4KB sector)");
		return -1;
	}

	addr = strtoul(argv[1], NULL, 0);

	shell_print(sh, "Erasing 4KB sector at address 0x%06X...", addr);

	ret = w25q128_sector_erase(addr);
	if (ret == 0) {
		shell_print(sh, "Sector erased successfully");
	} else {
		shell_error(sh, "Erase failed: %d", ret);
	}

	return ret;
}

/* Shell command: flash erase_chip */
static int cmdFlashEraseChip(const struct shell *sh, size_t argc, char **argv)
{
	int ret;

	shell_print(sh, "WARNING: This will erase the entire 16MB chip!");
	shell_print(sh, "This may take 20-100 seconds...");
	shell_print(sh, "Starting chip erase...");

	ret = w25q128_chip_erase();
	if (ret == 0) {
		shell_print(sh, "Chip erase completed successfully");
	} else {
		shell_error(sh, "Chip erase failed: %d", ret);
	}

	return ret;
}

/* Shell command: flash reset */
static int cmdFlashReset(const struct shell *sh, size_t argc, char **argv)
{
	int ret = w25q128_reset();
	if (ret == 0) {
		shell_print(sh, "Flash reset successfully");
	} else {
		shell_error(sh, "Flash reset failed: %d", ret);
	}
	return ret;
}

/* Register W25Q128 flash shell commands */
SHELL_STATIC_SUBCMD_SET_CREATE(flashCommands,
	SHELL_CMD(init, NULL, "Initialize W25Q128 flash", cmdFlashInit),
	SHELL_CMD(id, NULL, "Read JEDEC ID", cmdFlashId),
	SHELL_CMD(status, NULL, "Read status register", cmdFlashStatus),
	SHELL_CMD(read, NULL, "Read data: flash read <addr> <len>", cmdFlashRead),
	SHELL_CMD(write, NULL, "Write data: flash write <addr> <data...>", cmdFlashWrite),
	SHELL_CMD(erase, NULL, "Erase 4KB sector: flash erase <addr>", cmdFlashErase),
	SHELL_CMD(erase_chip, NULL, "Erase entire chip (WARNING!)", cmdFlashEraseChip),
	SHELL_CMD(reset, NULL, "Reset flash chip", cmdFlashReset),
	SHELL_SUBCMD_SET_END
);

SHELL_CMD_REGISTER(flash, &flashCommands, "W25Q128 Flash commands", NULL);

/* ===== voltOE Commands ===== */

/* Shell command: oeOn */
static int cmdOeOn(const struct shell *sh, size_t argc, char **argv)
{
	gpioVoltOEOn();
	shell_print(sh, "voltOE set to HIGH (3.3V)");
	return 0;
}

/* Shell command: oeOff */
static int cmdOeOff(const struct shell *sh, size_t argc, char **argv)
{
	gpioVoltOEOff();
	shell_print(sh, "voltOE set to LOW (GND)");
	return 0;
}

/* Shell command: oeStatus */
static int cmdOeStatus(const struct shell *sh, size_t argc, char **argv)
{
	int state = gpioVoltOEGetState();
	shell_print(sh, "voltOE (PA9) state: %s (%s)",
		    state ? "HIGH" : "LOW",
		    state ? "3.3V" : "GND");
	return 0;
}

SHELL_CMD_REGISTER(oeOn, NULL, "Set voltOE (PA9) HIGH (3.3V)", cmdOeOn);
SHELL_CMD_REGISTER(oeOff, NULL, "Set voltOE (PA9) LOW (GND)", cmdOeOff);
SHELL_CMD_REGISTER(oeStatus, NULL, "Show voltOE (PA9) status", cmdOeStatus);

void shellCommandsInit(void)
{
	/* Shell commands are automatically registered via SHELL_CMD_REGISTER macro */
	printk("Shell commands registered\n");
}