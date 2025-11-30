/*
 * Copyright (c) 2025
 * SPDX-License-Identifier: Apache-2.0
 *
 * Bare-metal SPI1 driver for STM32L476RG
 * Direct register access - bypasses Zephyr driver
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>
#include "spiHandler.h"

LOG_MODULE_REGISTER(spi_handler, LOG_LEVEL_DBG);

/* STM32L476 SPI1 Register Definitions */
#define SPI1_BASE           0x40013000UL
#define RCC_BASE            0x40021000UL

/* SPI1 Registers */
#define SPI1_CR1            (*(volatile uint32_t *)(SPI1_BASE + 0x00))
#define SPI1_CR2            (*(volatile uint32_t *)(SPI1_BASE + 0x04))
#define SPI1_SR             (*(volatile uint32_t *)(SPI1_BASE + 0x08))
#define SPI1_DR             (*(volatile uint32_t *)(SPI1_BASE + 0x0C))

/* RCC Registers */
#define RCC_APB2ENR         (*(volatile uint32_t *)(RCC_BASE + 0x60))
#define RCC_AHB2ENR         (*(volatile uint32_t *)(RCC_BASE + 0x4C))

/* GPIO Registers for Port A */
#define GPIOA_BASE          0x48000000UL
#define GPIOA_MODER         (*(volatile uint32_t *)(GPIOA_BASE + 0x00))
#define GPIOA_OTYPER        (*(volatile uint32_t *)(GPIOA_BASE + 0x04))
#define GPIOA_OSPEEDR       (*(volatile uint32_t *)(GPIOA_BASE + 0x08))
#define GPIOA_PUPDR         (*(volatile uint32_t *)(GPIOA_BASE + 0x0C))
#define GPIOA_AFR0          (*(volatile uint32_t *)(GPIOA_BASE + 0x20))

/* GPIO Registers for Port B */
#define GPIOB_BASE          0x48000400UL
#define GPIOB_MODER         (*(volatile uint32_t *)(GPIOB_BASE + 0x00))
#define GPIOB_OTYPER        (*(volatile uint32_t *)(GPIOB_BASE + 0x04))
#define GPIOB_OSPEEDR       (*(volatile uint32_t *)(GPIOB_BASE + 0x08))
#define GPIOB_PUPDR         (*(volatile uint32_t *)(GPIOB_BASE + 0x0C))
#define GPIOB_ODR           (*(volatile uint32_t *)(GPIOB_BASE + 0x14))
#define GPIOB_BSRR          (*(volatile uint32_t *)(GPIOB_BASE + 0x18))

/* SPI1 CR1 Bits */
#define SPI_CR1_CPHA        (1 << 0)
#define SPI_CR1_CPOL        (1 << 1)
#define SPI_CR1_MSTR        (1 << 2)
#define SPI_CR1_BR_Pos      3
#define SPI_CR1_BR_Msk      (0x7 << SPI_CR1_BR_Pos)
#define SPI_CR1_SPE         (1 << 6)
#define SPI_CR1_LSBFIRST    (1 << 7)
#define SPI_CR1_SSI         (1 << 8)
#define SPI_CR1_SSM         (1 << 9)
#define SPI_CR1_RXONLY      (1 << 10)
#define SPI_CR1_DFF         (1 << 11)
#define SPI_CR1_BIDIOE      (1 << 14)
#define SPI_CR1_BIDIMODE    (1 << 15)

/* SPI1 CR2 Bits */
#define SPI_CR2_RXDMAEN     (1 << 0)
#define SPI_CR2_TXDMAEN     (1 << 1)
#define SPI_CR2_SSOE        (1 << 2)
#define SPI_CR2_FRF         (1 << 4)
#define SPI_CR2_ERRIE       (1 << 5)
#define SPI_CR2_RXNEIE      (1 << 6)
#define SPI_CR2_TXEIE       (1 << 7)

/* SPI1 SR Bits */
#define SPI_SR_RXNE         (1 << 0)
#define SPI_SR_TXE          (1 << 1)
#define SPI_SR_BSY          (1 << 7)

/* RCC Bits */
#define RCC_APB2ENR_SPI1EN  (1 << 12)
#define RCC_AHB2ENR_GPIOAEN (1 << 0)
#define RCC_AHB2ENR_GPIOBEN (1 << 1)

/* CS Pins - PB6 (Flash) and PB5 (Motor) */
#define CS_FLASH_PIN              6
#define CS_MOTOR_PIN              5
#define CS_FLASH_DISABLE()        do { GPIOB_BSRR = (1 << CS_FLASH_PIN); __DSB(); } while(0)
#define CS_FLASH_ENABLE()         do { GPIOB_BSRR = (1 << (CS_FLASH_PIN + 16)); __DSB(); } while(0)
#define CS_MOTOR_DISABLE()        do { GPIOB_BSRR = (1 << CS_MOTOR_PIN); __DSB(); } while(0)
#define CS_MOTOR_ENABLE()         do { GPIOB_BSRR = (1 << (CS_MOTOR_PIN + 16)); __DSB(); } while(0)

int spiHandlerInit(void)
{
	printk("Initializing SPI1 with bare-metal register access...\n");

	/* Enable clocks for GPIOA, GPIOB, and SPI1 */
	RCC_AHB2ENR |= RCC_AHB2ENR_GPIOAEN | RCC_AHB2ENR_GPIOBEN;
	RCC_APB2ENR |= RCC_APB2ENR_SPI1EN;

	/* Configure PA5 (SCK), PA6 (MISO), PA7 (MOSI) as alternate function */
	/* PA5: Alternate function (AF5 for SPI1) */
	GPIOA_MODER &= ~(3 << (5 * 2));  /* Clear mode bits */
	GPIOA_MODER |= (2 << (5 * 2));   /* Alternate function mode */
	GPIOA_AFR0 &= ~(0xF << (5 * 4)); /* Clear AF bits */
	GPIOA_AFR0 |= (5 << (5 * 4));    /* AF5 = SPI1 */
	GPIOA_OSPEEDR |= (3 << (5 * 2)); /* High speed */
	GPIOA_OTYPER &= ~(1 << 5);       /* Push-pull */
	GPIOA_PUPDR &= ~(3 << (5 * 2));  /* No pull */

	/* PA6: MISO */
	GPIOA_MODER &= ~(3 << (6 * 2));
	GPIOA_MODER |= (2 << (6 * 2));
	GPIOA_AFR0 &= ~(0xF << (6 * 4));
	GPIOA_AFR0 |= (5 << (6 * 4));
	GPIOA_OSPEEDR |= (3 << (6 * 2));
	GPIOA_PUPDR &= ~(3 << (6 * 2));

	/* PA7: MOSI */
	GPIOA_MODER &= ~(3 << (7 * 2));
	GPIOA_MODER |= (2 << (7 * 2));
	GPIOA_AFR0 &= ~(0xF << (7 * 4));
	GPIOA_AFR0 |= (5 << (7 * 4));
	GPIOA_OSPEEDR |= (3 << (7 * 2));
	GPIOA_OTYPER &= ~(1 << 7);
	GPIOA_PUPDR &= ~(3 << (7 * 2));

	/* Configure PB6 as GPIO output for CS_FLASH */
	GPIOB_MODER &= ~(3 << (6 * 2));  /* Clear mode bits */
	GPIOB_MODER |= (1 << (6 * 2));   /* General purpose output */
	GPIOB_OTYPER &= ~(1 << 6);       /* Push-pull */
	GPIOB_OSPEEDR |= (3 << (6 * 2)); /* High speed */
	GPIOB_PUPDR &= ~(3 << (6 * 2));  /* No pull */
	CS_FLASH_DISABLE();              /* CS idle high */

	/* Configure PB5 as GPIO output for CS_MOTOR */
	GPIOB_MODER &= ~(3 << (5 * 2));  /* Clear mode bits */
	GPIOB_MODER |= (1 << (5 * 2));   /* General purpose output */
	GPIOB_OTYPER &= ~(1 << 5);       /* Push-pull */
	GPIOB_OSPEEDR |= (3 << (5 * 2)); /* High speed */
	GPIOB_PUPDR &= ~(3 << (5 * 2));  /* No pull */
	CS_MOTOR_DISABLE();              /* CS idle high */

	/* Configure SPI1 */
	SPI1_CR1 = 0; /* Reset */
	SPI1_CR2 = 0;

	/*
	 * CR1 Configuration:
	 * - MSTR: Master mode
	 * - SSM: Software slave management
	 * - SSI: Internal slave select
	 * - BR[2:0] = 011: fPCLK/16 (80MHz/16 = 5MHz, or with default 4MHz PCLK = 250kHz)
	 * - MSB first
	 * - CPOL = 0, CPHA = 0 (Mode 0)
	 */
	SPI1_CR1 = SPI_CR1_MSTR |         /* Master mode */
	           SPI_CR1_SSM |          /* Software slave management */
	           SPI_CR1_SSI |          /* Internal slave select high */
	           (3 << SPI_CR1_BR_Pos); /* Baudrate = fPCLK/16 */

	/* Enable SPI1 */
	SPI1_CR1 |= SPI_CR1_SPE;

	printk("SPI1 Bare-metal initialization complete\n");
	printk("  Pins: PA5 (SCK), PA6 (MISO), PA7 (MOSI)\n");
	printk("  CS Pins: PB6 (CS_FLASH), PB5 (CS_MOTOR)\n");
	printk("  Mode: Master, CPOL=0, CPHA=0, MSB first\n");
	printk("  CR1: 0x%08X\n", SPI1_CR1);
	printk("  CR2: 0x%08X\n", SPI1_CR2);
	printk("  SR:  0x%08X\n", SPI1_SR);

	return 0;
}

static inline void csEnable(spi_cs_pin_t cs_pin)
{
	if (cs_pin == SPI_CS_FLASH) {
		CS_FLASH_ENABLE();
	} else if (cs_pin == SPI_CS_MOTOR) {
		CS_MOTOR_ENABLE();
	}
}

static inline void csDisable(spi_cs_pin_t cs_pin)
{
	if (cs_pin == SPI_CS_FLASH) {
		CS_FLASH_DISABLE();
	} else if (cs_pin == SPI_CS_MOTOR) {
		CS_MOTOR_DISABLE();
	}
}

static uint8_t spi_transfer_byte(uint8_t data)
{
	uint32_t timeout;

	/* Wait for TXE (transmit buffer empty) */
	timeout = 10000;
	while (!(SPI1_SR & SPI_SR_TXE) && timeout--);

	/* Send data - use 8-bit access for 8-bit frame format */
	*(volatile uint8_t *)&SPI1_DR = data;

	/* Wait for RXNE (receive buffer not empty) */
	timeout = 10000;
	while (!(SPI1_SR & SPI_SR_RXNE) && timeout--);

	/* Read received data - use 8-bit access for 8-bit frame format */
	return *(volatile uint8_t *)&SPI1_DR;
}

int spiHandlerSend(spi_cs_pin_t cs_pin, const uint8_t *tx_data, size_t len)
{
	/* Assert CS (active low) */
	csEnable(cs_pin);

	/* Send each byte */
	for (size_t i = 0; i < len; i++) {
		spi_transfer_byte(tx_data[i]);
	}

	/* Deassert CS - transfer complete after last byte RXNE */
	csDisable(cs_pin);

	return 0;
}

int spiHandlerReceive(spi_cs_pin_t cs_pin, uint8_t *rx_data, size_t len)
{
	/* Assert CS */
	csEnable(cs_pin);

	/* Receive each byte (send dummy 0xFF) */
	for (size_t i = 0; i < len; i++) {
		rx_data[i] = spi_transfer_byte(0xFF);
	}

	/* Deassert CS - transfer complete after last byte RXNE */
	csDisable(cs_pin);

	return 0;
}

int spiHandlerTransfer(spi_cs_pin_t cs_pin, const uint8_t *tx_data, uint8_t *rx_data, size_t len)
{
	/* Assert CS */
	csEnable(cs_pin);

	/* Transfer each byte */
	for (size_t i = 0; i < len; i++) {
		rx_data[i] = spi_transfer_byte(tx_data[i]);
	}

	/* Deassert CS - transfer complete after last byte RXNE */
	csDisable(cs_pin);

	return 0;
}

int spiHandlerLoopbackTest(void)
{
	uint8_t tx_data[16];
	uint8_t rx_data[16];
	int ret;

	/* Initialize test pattern */
	for (int i = 0; i < sizeof(tx_data); i++) {
		tx_data[i] = i;
	}

	/* Clear receive buffer */
	memset(rx_data, 0, sizeof(rx_data));

	printk("Starting SPI loopback test...\n");
	printk("Note: For loopback test, connect PA7 (MOSI) to PA6 (MISO)\n");

	/* Perform transfer using CS_FLASH */
	ret = spiHandlerTransfer(SPI_CS_FLASH, tx_data, rx_data, sizeof(tx_data));
	if (ret < 0) {
		printk("SPI transfer failed: %d\n", ret);
		return ret;
	}

	/* Verify data */
	bool success = true;
	for (int i = 0; i < sizeof(tx_data); i++) {
		if (tx_data[i] != rx_data[i]) {
			printk("Mismatch at byte %d: sent 0x%02X, received 0x%02X\n",
				i, tx_data[i], rx_data[i]);
			success = false;
		}
	}

	if (success) {
		printk("Loopback test PASSED!\n");
		printk("Sent:     %02X %02X %02X %02X %02X %02X %02X %02X ...\n",
			tx_data[0], tx_data[1], tx_data[2], tx_data[3],
			tx_data[4], tx_data[5], tx_data[6], tx_data[7]);
		printk("Received: %02X %02X %02X %02X %02X %02X %02X %02X ...\n",
			rx_data[0], rx_data[1], rx_data[2], rx_data[3],
			rx_data[4], rx_data[5], rx_data[6], rx_data[7]);
		return 0;
	} else {
		printk("Loopback test FAILED!\n");
		return -EIO;
	}
}
