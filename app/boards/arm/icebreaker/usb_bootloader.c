/*
 * Copyright (c) 2026 Serene Industries
 *
 * SPDX-License-Identifier: MIT
 *
 * Restart into the UF2 bootloader when the computer asks for it: the USB serial port opened at 1200 baud, the
 * convention Arduino boards use. Studio opens the same port at another rate, so nothing else asks by accident.
 * The configurator uses it to update the keyboard with no key combination.
 */

#include <zephyr/device.h>
#include <zephyr/drivers/uart/cdc_acm.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/reboot.h>

#include <dt-bindings/zmk/reset.h>

#define TOUCH_BAUD 1200
/* long enough for the request to be answered and the port closed before the board leaves the bus */
#define TOUCH_DELAY K_MSEC(250)

static const struct device *const uart_dev = DEVICE_DT_GET(DT_CHOSEN(zmk_studio_rpc_uart));

static void to_bootloader(struct k_work *work) { sys_reboot(RST_UF2); }

static K_WORK_DELAYABLE_DEFINE(bootloader_work, to_bootloader);

static void rate_changed(const struct device *dev, uint32_t rate) {
    if (rate == TOUCH_BAUD) {
        k_work_schedule(&bootloader_work, TOUCH_DELAY);
    } else {
        k_work_cancel_delayable(&bootloader_work);
    }
}

static int usb_bootloader_init(void) {
    return cdc_acm_dte_rate_callback_set(uart_dev, rate_changed);
}

SYS_INIT(usb_bootloader_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
