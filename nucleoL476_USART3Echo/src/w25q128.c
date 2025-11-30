/*
 * Copyright (c) 2025
 * SPDX-License-Identifier: Apache-2.0
 *
 * W25Q128 SPI Flash Driver Implementation
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <errno.h>
#include <string.h>
#include "w25q128.h"
#include "spiHandler.h"

LOG_MODULE_REGISTER(w25q128, LOG_LEVEL_DBG);

int w25q128_init(void)
{
	uint8_t manufacturer;
	uint16_t device_id;
	int ret;

	LOG_INF("Initializing W25Q128 SPI Flash...");

	/* Read JEDEC ID to verify chip is present */
	ret = w25q128_read_jedec_id(&manufacturer, &device_id);
	if (ret < 0) {
		LOG_ERR("Failed to read JEDEC ID");
		return ret;
	}

	LOG_INF("JEDEC ID: Manufacturer=0x%02X, Device=0x%04X", manufacturer, device_id);

	/* Verify it's a W25Q128 */
	if (manufacturer != W25Q128_JEDEC_MANUFACTURER) {
		LOG_ERR("Invalid manufacturer ID (expected 0x%02X, got 0x%02X)",
			W25Q128_JEDEC_MANUFACTURER, manufacturer);
		return -ENODEV;
	}

	if (device_id != W25Q128_JEDEC_DEVICE_ID) {
		LOG_WRN("Device ID mismatch (expected 0x%04X, got 0x%04X)",
			W25Q128_JEDEC_DEVICE_ID, device_id);
	}

	/* Release from power-down in case it was in that state */
	uint8_t cmd = W25Q128_CMD_RELEASE_POWER_DOWN;
	ret = spiHandlerSend(SPI_CS_FLASH, &cmd, 1);
	if (ret < 0) {
		return ret;
	}

	k_msleep(1); /* tRES1 delay */

	LOG_INF("W25Q128 initialized successfully");
	return 0;
}

int w25q128_read_jedec_id(uint8_t *manufacturer, uint16_t *device_id)
{
	uint8_t tx_buf[4] = {W25Q128_CMD_READ_JEDEC_ID, 0x00, 0x00, 0x00};
	uint8_t rx_buf[4];
	int ret;

	ret = spiHandlerTransfer(SPI_CS_FLASH, tx_buf, rx_buf, sizeof(tx_buf));
	if (ret < 0) {
		return ret;
	}

	*manufacturer = rx_buf[1];
	*device_id = (rx_buf[2] << 8) | rx_buf[3];

	return 0;
}

int w25q128_read_status(void)
{
	uint8_t tx_buf[2] = {W25Q128_CMD_READ_STATUS_REG1, 0x00};
	uint8_t rx_buf[2];
	int ret;

	ret = spiHandlerTransfer(SPI_CS_FLASH, tx_buf, rx_buf, sizeof(tx_buf));
	if (ret < 0) {
		return ret;
	}

	return rx_buf[1];
}

int w25q128_wait_ready(uint32_t timeout_ms)
{
	uint32_t start_time = k_uptime_get_32();
	int status;

	while (1) {
		status = w25q128_read_status();
		if (status < 0) {
			return status;
		}

		if (!(status & W25Q128_STATUS_BUSY)) {
			return 0; /* Ready */
		}

		if (k_uptime_get_32() - start_time > timeout_ms) {
			LOG_ERR("Timeout waiting for flash ready");
			return -ETIMEDOUT;
		}

		k_yield(); /* Allow other threads to run */
	}
}

int w25q128_write_enable(void)
{
	uint8_t cmd = W25Q128_CMD_WRITE_ENABLE;
	int ret;

	ret = spiHandlerSend(SPI_CS_FLASH, &cmd, 1);
	if (ret < 0) {
		return ret;
	}

	/* Verify WEL bit is set */
	int status = w25q128_read_status();
	if (status < 0) {
		return status;
	}

	if (!(status & W25Q128_STATUS_WEL)) {
		LOG_ERR("Write enable failed - WEL bit not set");
		return -EIO;
	}

	return 0;
}

int w25q128_write_disable(void)
{
	uint8_t cmd = W25Q128_CMD_WRITE_DISABLE;
	return spiHandlerSend(SPI_CS_FLASH, &cmd, 1);
}

int w25q128_read(uint32_t addr, uint8_t *buf, size_t len)
{
	uint8_t cmd[4];
	int ret;

	if (addr + len > W25Q128_TOTAL_SIZE) {
		LOG_ERR("Read address out of range");
		return -EINVAL;
	}

	/* Wait for any previous operation to complete */
	ret = w25q128_wait_ready(1000);
	if (ret < 0) {
		return ret;
	}

	/* Send read command + 24-bit address */
	cmd[0] = W25Q128_CMD_READ_DATA;
	cmd[1] = (addr >> 16) & 0xFF;
	cmd[2] = (addr >> 8) & 0xFF;
	cmd[3] = addr & 0xFF;

	/* For read, we need to send command+address, then receive data */
	/* Use transfer for command, then continue reading */
	uint8_t tx_dummy[256];
	uint8_t rx_temp[260]; /* 4 bytes cmd + up to 256 data */

	memset(tx_dummy, 0x00, sizeof(tx_dummy));

	/* Read in chunks if needed */
	size_t remaining = len;
	size_t offset = 0;

	while (remaining > 0) {
		size_t chunk_size = (remaining > 256) ? 256 : remaining;
		uint8_t tx_buf[260]; /* cmd + data */
		uint8_t rx_buf[260];

		if (offset == 0) {
			/* First chunk - include command and address */
			tx_buf[0] = W25Q128_CMD_READ_DATA;
			tx_buf[1] = ((addr + offset) >> 16) & 0xFF;
			tx_buf[2] = ((addr + offset) >> 8) & 0xFF;
			tx_buf[3] = (addr + offset) & 0xFF;
			memset(&tx_buf[4], 0x00, chunk_size);

			ret = spiHandlerTransfer(SPI_CS_FLASH, tx_buf, rx_buf, 4 + chunk_size);
			if (ret < 0) {
				return ret;
			}

			memcpy(&buf[offset], &rx_buf[4], chunk_size);
		} else {
			/* Subsequent chunks - new command each time */
			tx_buf[0] = W25Q128_CMD_READ_DATA;
			tx_buf[1] = ((addr + offset) >> 16) & 0xFF;
			tx_buf[2] = ((addr + offset) >> 8) & 0xFF;
			tx_buf[3] = (addr + offset) & 0xFF;
			memset(&tx_buf[4], 0x00, chunk_size);

			ret = spiHandlerTransfer(SPI_CS_FLASH, tx_buf, rx_buf, 4 + chunk_size);
			if (ret < 0) {
				return ret;
			}

			memcpy(&buf[offset], &rx_buf[4], chunk_size);
		}

		offset += chunk_size;
		remaining -= chunk_size;
	}

	return 0;
}

int w25q128_page_program(uint32_t addr, const uint8_t *buf, size_t len)
{
	uint8_t cmd[260]; /* 4 bytes cmd+addr + 256 bytes data max */
	int ret;

	if (len > W25Q128_PAGE_SIZE) {
		LOG_ERR("Page program size too large (%u > %u)", len, W25Q128_PAGE_SIZE);
		return -EINVAL;
	}

	if (addr + len > W25Q128_TOTAL_SIZE) {
		LOG_ERR("Program address out of range");
		return -EINVAL;
	}

	/* Check page alignment */
	if ((addr & (W25Q128_PAGE_SIZE - 1)) + len > W25Q128_PAGE_SIZE) {
		LOG_ERR("Page program crosses page boundary");
		return -EINVAL;
	}

	/* Wait for ready */
	ret = w25q128_wait_ready(1000);
	if (ret < 0) {
		return ret;
	}

	/* Enable write */
	ret = w25q128_write_enable();
	if (ret < 0) {
		return ret;
	}

	/* Build command: cmd + 24-bit address + data */
	cmd[0] = W25Q128_CMD_PAGE_PROGRAM;
	cmd[1] = (addr >> 16) & 0xFF;
	cmd[2] = (addr >> 8) & 0xFF;
	cmd[3] = addr & 0xFF;
	memcpy(&cmd[4], buf, len);

	/* Send command */
	ret = spiHandlerSend(SPI_CS_FLASH, cmd, 4 + len);
	if (ret < 0) {
		return ret;
	}

	/* Wait for programming to complete */
	ret = w25q128_wait_ready(100);
	if (ret < 0) {
		return ret;
	}

	return 0;
}

int w25q128_sector_erase(uint32_t addr)
{
	uint8_t cmd[4];
	int ret;

	if (addr >= W25Q128_TOTAL_SIZE) {
		LOG_ERR("Erase address out of range");
		return -EINVAL;
	}

	/* Wait for ready */
	ret = w25q128_wait_ready(1000);
	if (ret < 0) {
		return ret;
	}

	/* Enable write */
	ret = w25q128_write_enable();
	if (ret < 0) {
		return ret;
	}

	/* Build command: cmd + 24-bit address */
	cmd[0] = W25Q128_CMD_SECTOR_ERASE;
	cmd[1] = (addr >> 16) & 0xFF;
	cmd[2] = (addr >> 8) & 0xFF;
	cmd[3] = addr & 0xFF;

	/* Send command */
	ret = spiHandlerSend(SPI_CS_FLASH, cmd, sizeof(cmd));
	if (ret < 0) {
		return ret;
	}

	/* Wait for erase to complete (sector erase can take up to 400ms) */
	ret = w25q128_wait_ready(500);
	if (ret < 0) {
		return ret;
	}

	return 0;
}

int w25q128_block_erase_64k(uint32_t addr)
{
	uint8_t cmd[4];
	int ret;

	if (addr >= W25Q128_TOTAL_SIZE) {
		LOG_ERR("Erase address out of range");
		return -EINVAL;
	}

	/* Wait for ready */
	ret = w25q128_wait_ready(1000);
	if (ret < 0) {
		return ret;
	}

	/* Enable write */
	ret = w25q128_write_enable();
	if (ret < 0) {
		return ret;
	}

	/* Build command: cmd + 24-bit address */
	cmd[0] = W25Q128_CMD_BLOCK_ERASE_64K;
	cmd[1] = (addr >> 16) & 0xFF;
	cmd[2] = (addr >> 8) & 0xFF;
	cmd[3] = addr & 0xFF;

	/* Send command */
	ret = spiHandlerSend(SPI_CS_FLASH, cmd, sizeof(cmd));
	if (ret < 0) {
		return ret;
	}

	/* Wait for erase to complete (block erase can take up to 2s) */
	ret = w25q128_wait_ready(3000);
	if (ret < 0) {
		return ret;
	}

	return 0;
}

int w25q128_chip_erase(void)
{
	uint8_t cmd = W25Q128_CMD_CHIP_ERASE;
	int ret;

	/* Wait for ready */
	ret = w25q128_wait_ready(1000);
	if (ret < 0) {
		return ret;
	}

	/* Enable write */
	ret = w25q128_write_enable();
	if (ret < 0) {
		return ret;
	}

	/* Send command */
	ret = spiHandlerSend(SPI_CS_FLASH, &cmd, 1);
	if (ret < 0) {
		return ret;
	}

	LOG_INF("Chip erase started - this may take 20-100 seconds...");

	/* Wait for erase to complete (chip erase can take up to 100s) */
	ret = w25q128_wait_ready(120000);
	if (ret < 0) {
		return ret;
	}

	LOG_INF("Chip erase completed");
	return 0;
}

int w25q128_reset(void)
{
	uint8_t cmd;
	int ret;

	/* Enable Reset */
	cmd = W25Q128_CMD_ENABLE_RESET;
	ret = spiHandlerSend(SPI_CS_FLASH, &cmd, 1);
	if (ret < 0) {
		return ret;
	}

	/* Reset */
	cmd = W25Q128_CMD_RESET;
	ret = spiHandlerSend(SPI_CS_FLASH, &cmd, 1);
	if (ret < 0) {
		return ret;
	}

	/* Wait for reset to complete */
	k_msleep(1);

	return 0;
}
