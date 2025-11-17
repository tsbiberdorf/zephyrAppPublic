/*
 * Copyright (c) 2025
 * SPDX-License-Identifier: Apache-2.0
 *
 * W25Q128 SPI Flash Driver
 * 128Mbit (16MB) NOR Flash Memory
 */

#ifndef W25Q128_H
#define W25Q128_H

#include <stdint.h>
#include <stddef.h>

/* W25Q128 Commands */
#define W25Q128_CMD_WRITE_ENABLE        0x06
#define W25Q128_CMD_WRITE_DISABLE       0x04
#define W25Q128_CMD_READ_STATUS_REG1    0x05
#define W25Q128_CMD_READ_STATUS_REG2    0x35
#define W25Q128_CMD_WRITE_STATUS_REG    0x01
#define W25Q128_CMD_PAGE_PROGRAM        0x02
#define W25Q128_CMD_QUAD_PAGE_PROGRAM   0x32
#define W25Q128_CMD_SECTOR_ERASE        0x20
#define W25Q128_CMD_BLOCK_ERASE_32K     0x52
#define W25Q128_CMD_BLOCK_ERASE_64K     0xD8
#define W25Q128_CMD_CHIP_ERASE          0xC7
#define W25Q128_CMD_READ_DATA           0x03
#define W25Q128_CMD_FAST_READ           0x0B
#define W25Q128_CMD_READ_JEDEC_ID       0x9F
#define W25Q128_CMD_READ_UNIQUE_ID      0x4B
#define W25Q128_CMD_POWER_DOWN          0xB9
#define W25Q128_CMD_RELEASE_POWER_DOWN  0xAB
#define W25Q128_CMD_ENABLE_RESET        0x66
#define W25Q128_CMD_RESET               0x99

/* Status Register Bits */
#define W25Q128_STATUS_BUSY             (1 << 0)
#define W25Q128_STATUS_WEL              (1 << 1)  /* Write Enable Latch */
#define W25Q128_STATUS_BP0              (1 << 2)  /* Block Protect bits */
#define W25Q128_STATUS_BP1              (1 << 3)
#define W25Q128_STATUS_BP2              (1 << 4)
#define W25Q128_STATUS_TB               (1 << 5)  /* Top/Bottom Protect */
#define W25Q128_STATUS_SEC              (1 << 6)  /* Sector Protect */
#define W25Q128_STATUS_SRP              (1 << 7)  /* Status Register Protect */

/* Flash Parameters */
#define W25Q128_PAGE_SIZE               256       /* 256 bytes per page */
#define W25Q128_SECTOR_SIZE             4096      /* 4KB per sector */
#define W25Q128_BLOCK_SIZE_32K          32768     /* 32KB block */
#define W25Q128_BLOCK_SIZE_64K          65536     /* 64KB block */
#define W25Q128_TOTAL_SIZE              16777216  /* 16MB total */
#define W25Q128_NUM_PAGES               65536
#define W25Q128_NUM_SECTORS             4096
#define W25Q128_NUM_BLOCKS_64K          256

/* JEDEC ID for W25Q128 */
#define W25Q128_JEDEC_MANUFACTURER      0xEF      /* Winbond */
#define W25Q128_JEDEC_DEVICE_ID         0x4018    /* W25Q128 */

/**
 * @brief Initialize the W25Q128 flash chip
 * @return 0 on success, negative error code on failure
 */
int w25q128_init(void);

/**
 * @brief Read JEDEC ID (Manufacturer and Device ID)
 * @param manufacturer Pointer to store manufacturer ID
 * @param device_id Pointer to store device ID (16-bit)
 * @return 0 on success, negative error code on failure
 */
int w25q128_read_jedec_id(uint8_t *manufacturer, uint16_t *device_id);

/**
 * @brief Read status register
 * @return Status register value, or negative error code
 */
int w25q128_read_status(void);

/**
 * @brief Wait for flash to become ready (not busy)
 * @param timeout_ms Maximum time to wait in milliseconds
 * @return 0 if ready, -ETIMEDOUT if timeout
 */
int w25q128_wait_ready(uint32_t timeout_ms);

/**
 * @brief Enable write operations
 * @return 0 on success, negative error code on failure
 */
int w25q128_write_enable(void);

/**
 * @brief Disable write operations
 * @return 0 on success, negative error code on failure
 */
int w25q128_write_disable(void);

/**
 * @brief Read data from flash
 * @param addr 24-bit address to read from
 * @param buf Buffer to store read data
 * @param len Number of bytes to read
 * @return 0 on success, negative error code on failure
 */
int w25q128_read(uint32_t addr, uint8_t *buf, size_t len);

/**
 * @brief Program a page (up to 256 bytes)
 * @param addr 24-bit address to program (must be page-aligned)
 * @param buf Data to write
 * @param len Number of bytes to write (max 256)
 * @return 0 on success, negative error code on failure
 */
int w25q128_page_program(uint32_t addr, const uint8_t *buf, size_t len);

/**
 * @brief Erase a 4KB sector
 * @param addr Address within the sector to erase
 * @return 0 on success, negative error code on failure
 */
int w25q128_sector_erase(uint32_t addr);

/**
 * @brief Erase a 64KB block
 * @param addr Address within the block to erase
 * @return 0 on success, negative error code on failure
 */
int w25q128_block_erase_64k(uint32_t addr);

/**
 * @brief Erase entire chip
 * @return 0 on success, negative error code on failure
 */
int w25q128_chip_erase(void);

/**
 * @brief Reset the flash chip
 * @return 0 on success, negative error code on failure
 */
int w25q128_reset(void);

#endif /* W25Q128_H */
