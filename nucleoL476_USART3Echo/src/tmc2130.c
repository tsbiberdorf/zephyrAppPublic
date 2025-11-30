
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <errno.h>
#include <string.h>
#include "spiHandler.h"
#include "tmc2130.h"

LOG_MODULE_REGISTER(tmc2130, LOG_LEVEL_DBG);

int tmc2130SpiTest(void)
{
    uint8_t tx_data[4] = {0x00, 0x01, 0x02, 0x03};
    uint8_t rx_data[4] = {0};
    int ret;

    LOG_INF("Starting TMC2130 SPI loopback test...");

    ret = spiHandlerTransfer(SPI_CS_MOTOR, tx_data, rx_data, sizeof(tx_data));
    if (ret < 0) {
        LOG_ERR("SPI transfer failed: %d", ret);
        return ret;
    }

    LOG_INF("Transmitted data: %02X %02X %02X %02X",
        tx_data[0], tx_data[1], tx_data[2], tx_data[3]);
    LOG_INF("Received data:    %02X %02X %02X %02X",
        rx_data[0], rx_data[1], rx_data[2], rx_data[3]);

    /* Simple check: received data should match transmitted data */
    for (size_t i = 0; i < sizeof(tx_data); i++) {
        if (rx_data[i] != tx_data[i]) {
            LOG_ERR("Data mismatch at index %zu: sent %02X, received %02X",
                i, tx_data[i], rx_data[i]);
            return -EIO;
        }
    }

    LOG_INF("TMC2130 SPI loopback test PASSED");
    return 0;
}   

