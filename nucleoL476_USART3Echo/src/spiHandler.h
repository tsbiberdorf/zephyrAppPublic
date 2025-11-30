/*
 * Copyright (c) 2025
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef SPI_HANDLER_H
#define SPI_HANDLER_H

#include <zephyr/kernel.h>

/**
 * @brief Chip select pin selection
 */
typedef enum {
	SPI_CS_FLASH = 0,  /* PB6 - Flash chip select */
	SPI_CS_MOTOR = 1   /* PB5 - Motor chip select */
} spi_cs_pin_t;

/**
 * @brief Initialize the SPI handler
 *
 * @return 0 on success, negative errno code on failure
 */
int spiHandlerInit(void);

/**
 * @brief Perform a loopback test on the SPI bus
 *
 * This sends test data and verifies received data matches
 * (requires MOSI connected to MISO for loopback)
 *
 * @return 0 on success, negative errno code on failure
 */
int spiHandlerLoopbackTest(void);

/**
 * @brief Send data over SPI
 *
 * @param cs_pin Chip select pin to use
 * @param tx_data Pointer to transmit buffer
 * @param len Length of data to send
 * @return 0 on success, negative errno code on failure
 */
int spiHandlerSend(spi_cs_pin_t cs_pin, const uint8_t *tx_data, size_t len);

/**
 * @brief Receive data over SPI
 *
 * @param cs_pin Chip select pin to use
 * @param rx_data Pointer to receive buffer
 * @param len Length of data to receive
 * @return 0 on success, negative errno code on failure
 */
int spiHandlerReceive(spi_cs_pin_t cs_pin, uint8_t *rx_data, size_t len);

/**
 * @brief Transfer data over SPI (simultaneous send/receive)
 *
 * @param cs_pin Chip select pin to use
 * @param tx_data Pointer to transmit buffer
 * @param rx_data Pointer to receive buffer
 * @param len Length of data to transfer
 * @return 0 on success, negative errno code on failure
 */
int spiHandlerTransfer(spi_cs_pin_t cs_pin, const uint8_t *tx_data, uint8_t *rx_data, size_t len);

#endif /* SPI_HANDLER_H */
