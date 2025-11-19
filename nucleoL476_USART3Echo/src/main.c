/*
 * Copyright (c) 2025
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include "gpioHandler.h"
#include "shellCommands.h"
#include "dvkUart.h"
#include "spiHandler.h"
#include "main.h"

int main(void)
{
	int ret;

	/* Initialize GPIO handler */
	ret = gpioHandlerInit();
	if (ret < 0) {
		return -1;
	}

	/* Initialize voltOE GPIO */
	ret = gpioVoltOEInit();
	if (ret < 0) {
		return -1;
	}

	/* Initialize shell commands */
	shellCommandsInit();

	/* Initialize UART handler */
	ret = dvkUartInit();
	if (ret < 0) {
		return -1;
	}

	/* Initialize SPI handler */
	ret = spiHandlerInit();
	if (ret < 0) {
		printk("Warning: SPI handler initialization failed: %d\n", ret);
		/* Continue anyway - not critical */
	}

	/* Print application banner */
	printk("\n");
	printk("========================================\n");
	printk("Nucleo-L476RG USART3 Echo with LED Control %d.%d.%d.%d\n",
	       MAJOR_VERSION, MINOR_VERSION, PATCH_VERSION, BUILD_VERSION);
	printk("========================================\n");
	printk("\nAvailable commands:\n");
	printk("  led on          - Turn LED on\n");
	printk("  led off         - Turn LED off\n");
	printk("  led flash [ms]  - Flash LED (optional period in ms)\n");
	printk("  led status      - Show current LED status\n");
	printk("\n");
	printk("  spi test        - Run SPI loopback test\n");
	printk("  spi send        - Send data over SPI\n");
	printk("  spi transfer    - Transfer data over SPI\n");
	printk("\nDefault mode: Flashing at %d ms\n", gpioHandlerGetFlashPeriod());
	printk("\nUSART3 Echo: Connect to PC3 (RX) and PC4 (TX)\n");
	printk("SPI1: PA5 (SCK), PA6 (MISO), PA7 (MOSI), PB6 (CS)\n");
	printk("========================================\n\n");

	/* Main thread can sleep - LED control is handled by the dedicated thread */
	while (1) {
		k_sleep(K_FOREVER);
	}

	return 0;
}
