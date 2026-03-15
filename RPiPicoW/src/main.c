/*
 * Raspberry Pi Pico W - Remote control via TCP/MQTT bridge.
 * SPDX-License-Identifier: Apache-2.0
 *
 * Build with overlay-rpi4.conf: WiFi + TCP client to RPi4 (MQTT bridge).
 * Commands: gpio,PIN,VAL (PIN=0|1 for GP2|GP3, VAL=0|1). LEDs on GP2 and GP3.
 * TMP36 on ADC0 (GP26): temp command returns temperature in °C.
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/devicetree.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#if defined(CONFIG_NETWORKING)
#include <zephyr/net/socket.h>
#include <zephyr/net/net_mgmt.h>
#include <zephyr/net/net_event.h>
#include <zephyr/net/net_if.h>
#include <errno.h>
#endif

LOG_MODULE_REGISTER(picow_remote, LOG_LEVEL_INF);

/* LED GPIOs: GP2 and GP3 (physical pins 4 and 5). GP0/GP1 are UART. */
#define LED0_PIN  2
#define LED1_PIN  3
#define LED_PIN_MAX 2
#define GPIO0_NODE DT_NODELABEL(gpio0)

#if defined(CONFIG_ADC)
/* RP2040 SoC uses label "adc" for the ADC controller (GP26 = channel 0). */
#define ADC_NODE DT_NODELABEL(adc)
/* TMP36 on ADC0 channel 0 (GP26). Pico ADC 12-bit, 3.3V ref. */
#define TMP36_ADC_CHANNEL 0
#define ADC_RESOLUTION 12
#define ADC_REF_MV 3300
#endif

static const struct device *gpio_dev;
static gpio_pin_t led_pins[LED_PIN_MAX] = { LED0_PIN, LED1_PIN };

static int gpio_set(uint8_t pin, int value)
{
	if (pin >= LED_PIN_MAX || !gpio_dev) return -EINVAL;
	return gpio_pin_set(gpio_dev, led_pins[pin], value ? 1 : 0);
}

/* Parse "gpio,PIN,VAL" and set GPIO. Returns 0 on success. */
static int parse_gpio_cmd(char *line, size_t len)
{
	unsigned int pin, val;
	char *rest = line;
	if (len < 8) return -EINVAL;
	line[len] = '\0';
	if (strncmp(rest, "gpio,", 5) != 0) return -EINVAL;
	rest += 5;
	pin = (unsigned int)strtoul(rest, &rest, 10);
	if (*rest != ',') return -EINVAL;
	rest++;
	val = (unsigned int)strtoul(rest, &rest, 10);
	if (pin >= LED_PIN_MAX || val > 1) return -EINVAL;
	return gpio_set((uint8_t)pin, (int)val);
}

#if defined(CONFIG_ADC)
/* Read TMP36 on ADC0 channel 0 (GP26). Returns temperature in °C; on error returns -999.0f. */
static float tmp36_read_temp(void)
{
	const struct device *adc_dev = DEVICE_DT_GET(ADC_NODE);
	/* Driver writes 16-bit per sample; use 16-bit buffer so we don't read garbage in high bits. */
	int16_t raw_buf;
	struct adc_channel_cfg ch_cfg = {
		.gain = ADC_GAIN_1,
		.reference = ADC_REF_INTERNAL,
		.acquisition_time = ADC_ACQ_TIME_DEFAULT,
		.channel_id = TMP36_ADC_CHANNEL,
	};
	struct adc_sequence seq = {
		.channels = BIT(TMP36_ADC_CHANNEL),
		.buffer = &raw_buf,
		.buffer_size = sizeof(raw_buf),
		.resolution = ADC_RESOLUTION,
	};

	if (!device_is_ready(adc_dev)) {
		LOG_ERR("ADC device not ready");
		return -999.0f;
	}
	if (adc_channel_setup(adc_dev, &ch_cfg) != 0) {
		LOG_ERR("ADC channel setup failed");
		return -999.0f;
	}
	if (adc_read(adc_dev, &seq) != 0) {
		LOG_ERR("ADC read failed");
		return -999.0f;
	}
	/* 12-bit value 0..4095 in low bits. TMP36: temp_C = (V_mV/1000 - 0.5) * 100. */
	uint32_t raw12 = (uint16_t)raw_buf & 0xFFF;
	int32_t mv = (int32_t)raw12 * ADC_REF_MV / (1 << ADC_RESOLUTION);
	float temp = (mv / 1000.0f - 0.5f) * 100.0f;
	return temp;
}

/* Format temperature for console/TCP without %f (CONFIG_PRINTF_FLOAT may be disabled). */
static void format_temp_c(char *buf, size_t buf_size, float t)
{
	int whole = (int)t;
	int tenths = (int)((t - (float)whole) * 10);
	if (tenths < 0)
		tenths = -tenths;
	snprintf(buf, buf_size, "%d.%d", whole, tenths);
}
#endif

#if defined(CONFIG_NETWORKING)
#define STACK_SIZE 2048
#define RECV_BUF_SIZE 64
#define SEND_BUF_SIZE 80
static K_SEM_DEFINE(net_ready_sem, 0, 1);

static void net_mgmt_event_handler(struct net_mgmt_event_callback *cb,
				   uint64_t event, struct net_if *iface)
{
	if (event == NET_EVENT_IPV4_ADDR_ADD) k_sem_give(&net_ready_sem);
}
static struct net_mgmt_event_callback net_mgmt_cb;

static int wait_for_network(void)
{
	net_mgmt_init_event_callback(&net_mgmt_cb, net_mgmt_event_handler, NET_EVENT_IPV4_ADDR_ADD);
	net_mgmt_add_event_callback(&net_mgmt_cb);
	LOG_INF("Waiting for network (DHCP)...");
	if (k_sem_take(&net_ready_sem, K_SECONDS(30)) != 0) {
		LOG_ERR("Timeout waiting for network");
		return -ETIMEDOUT;
	}
	LOG_INF("Network ready");
	return 0;
}

static int run_tcp_client(void)
{
	struct sockaddr_in server_addr;
	int len;
	int sock = zsock_socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (sock < 0) return -errno;
	memset(&server_addr, 0, sizeof(server_addr));
	server_addr.sin_family = AF_INET;
	server_addr.sin_port = htons(CONFIG_SERVER_PORT);
	if (zsock_inet_pton(AF_INET, CONFIG_SERVER_IP_ADDR, &server_addr.sin_addr) != 1) {
		zsock_close(sock);
		return -EINVAL;
	}
	if (zsock_connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) != 0) {
		zsock_close(sock);
		return -errno;
	}
	LOG_INF("Connected");
#if defined(CONFIG_ADC)
	float t = tmp36_read_temp();
	char send_buf[SEND_BUF_SIZE];
	char tstr[12];
	format_temp_c(tstr, sizeof(tstr), t);
	len = snprintf(send_buf, sizeof(send_buf), "Hello from Pico W, temp=%s C\n", tstr);
	if (len > 0 && len < (int)sizeof(send_buf))
		zsock_send(sock, send_buf, (size_t)len, 0);
	else
		zsock_send(sock, "Hello from Pico W\n", 18, 0);
#else
	zsock_send(sock, "Hello from Pico W\n", 18, 0);
#endif
	char recv_buf[RECV_BUF_SIZE];
	size_t fill = 0;
	while (true) {
		struct zsock_pollfd fds = { .fd = sock, .events = ZSOCK_POLLIN };
		if (zsock_poll(&fds, 1, 500) <= 0) continue;
		if (!(fds.revents & ZSOCK_POLLIN)) {
			if (fds.revents & (ZSOCK_POLLHUP | ZSOCK_POLLERR)) break;
			continue;
		}
		ssize_t n = zsock_recv(sock, recv_buf + fill, RECV_BUF_SIZE - 1 - fill, 0);
		if (n <= 0) break;
		fill += (size_t)n;
		recv_buf[fill] = '\0';
		char *nl = strchr(recv_buf, '\n');
		if (nl) {
			*nl = '\0';
			size_t line_len = (size_t)(nl - recv_buf);
#if defined(CONFIG_ADC)
			if (line_len == 4 && strncmp(recv_buf, "temp", 4) == 0) {
				float t = tmp36_read_temp();
				char send_buf[SEND_BUF_SIZE];
				char tstr[12];
				format_temp_c(tstr, sizeof(tstr), t);
				len = snprintf(send_buf, sizeof(send_buf), "temp,%s\n", tstr);
				if (len > 0 && len < (int)sizeof(send_buf))
					zsock_send(sock, send_buf, (size_t)len, 0);
				else
					zsock_send(sock, "temp,err\n", 9, 0);
			} else
#endif
			if (parse_gpio_cmd(recv_buf, line_len) == 0)
				zsock_send(sock, "ok\n", 3, 0);
			memmove(recv_buf, nl + 1, fill - line_len - 1);
			fill -= line_len + 1;
		}
		if (fill >= (size_t)(RECV_BUF_SIZE - 1)) fill = 0;
	}
	zsock_close(sock);
	return 0;
}

static void tcp_client_thread(void *p1, void *p2, void *p3)
{
	ARG_UNUSED(p1); ARG_UNUSED(p2); ARG_UNUSED(p3);
	gpio_dev = DEVICE_DT_GET(GPIO0_NODE);
	if (!device_is_ready(gpio_dev)) { LOG_ERR("GPIO not ready"); return; }
	for (int i = 0; i < LED_PIN_MAX; i++)
		gpio_pin_configure(gpio_dev, led_pins[i], GPIO_OUTPUT_INACTIVE);
	if (wait_for_network() != 0) return;
	while (true) {
		run_tcp_client();
		k_sleep(K_SECONDS(5));
	}
}
K_THREAD_DEFINE(tcp_client_tid, STACK_SIZE, tcp_client_thread, NULL, NULL, NULL, 5, 0, 0);
#endif /* CONFIG_NETWORKING */

#if defined(CONFIG_ADC)
#define TEMP_ECHO_STACK_SIZE 512
#define TEMP_ECHO_INTERVAL_SEC 10
static void temp_echo_thread(void *p1, void *p2, void *p3)
{
	ARG_UNUSED(p1); ARG_UNUSED(p2); ARG_UNUSED(p3);
	k_sleep(K_SECONDS(1)); /* allow ADC/GPIO to init */
	while (true) {
		float t = tmp36_read_temp();
		char tstr[12];
		format_temp_c(tstr, sizeof(tstr), t);
		printk("temp=%s C\n", tstr);
		k_sleep(K_SECONDS(TEMP_ECHO_INTERVAL_SEC));
	}
}
K_THREAD_DEFINE(temp_echo_tid, TEMP_ECHO_STACK_SIZE, temp_echo_thread, NULL, NULL, NULL, 5, 0, 0);
#endif

int main(void)
{
#if defined(CONFIG_NETWORKING)
	printk("\n[UART0] RPi Pico W TCP client -> " CONFIG_SERVER_IP_ADDR ":%d\n", CONFIG_SERVER_PORT);
#endif
	return 0;
}
