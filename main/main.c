// HELLO! ONE MORE TIME

#include <stdio.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "tinyusb.h"
#include "class/hid/hid_device.h"

#define TAG "gamepad_test"
#define BTN_GPIO GPIO_NUM_2
#define HID_REPORT_ID_GAMEPAD 1

static const uint8_t s_hid_report_descriptor[] = {
    TUD_HID_REPORT_DESC_GAMEPAD(HID_REPORT_ID(HID_REPORT_ID_GAMEPAD))
};

static const char *s_hid_string_desc[] = {
    (const char[]){ 0x09, 0x04 },
    "Eggo Tech",
    "XIAO S3 Gamepad Test",
    "000001",
    "HID Gamepad Interface",
};

uint8_t const *tud_hid_descriptor_report_cb(uint8_t instance) {
    (void)instance;
    return s_hid_report_descriptor;
}

uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type, uint8_t *buffer, uint16_t reqlen)

{
    (void)instance;
    (void)report_id;
    (void)report_type;
    (void)buffer;
    (void)reqlen;
    return 0;
}

void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type, uint8_t const *buffer, uint16_t bufsize)

{
    (void)instance;
    (void)report_id;
    (void)report_type;
    (void)buffer;
    (void)bufsize;
}

typedef struct {
    int8_t x;
    int8_t y;
    int8_t z;
    int8_t rz;
    int8_t rx;
    int8_t ry;
    uint8_t hat;
    uint32_t buttons;
} app_gamepad_report_t;

static bool send_gamepad_buttons(uint32_t buttons) {
    if (!tud_hid_ready()) {
        return false;
    }
    app_gamepad_report_t report = {
        .x = 0,
        .y = 0,
        .z = 0,
        .rz = 0,
        .rx = 0,
        .ry = 0,
        .hat = GAMEPAD_HAT_CENTERED,
        .buttons = buttons,
    };
    return tud_hid_report(HID_REPORT_ID_GAMEPAD, &report, sizeof(report));
}

void app_main(void)
{
    gpio_config_t btn_conf = {
        .pin_bit_mask = (1ULL << BTN_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&btn_conf));

    const tinyusb_config_t tusb_cfg = {
        .port = TINYUSB_PORT_FULL_SPEED_0,
        .phy = {
            .skip_setup = false,
            .self_powered = false,
            .vbus_monitor_io = -1,
        },
        .task = {0},
        .descriptor = {
            .device = NULL,
            .qualifier = NULL,
            .string = s_hid_string_desc,
            .string_count = sizeof(s_hid_string_desc) / sizeof(s_hid_string_desc[0]),
            .full_speed_config = NULL,
            .high_speed_config = NULL,
        },
        .pm_lock_enable = false,
        .event_cb = NULL,
        .event_arg = NULL,
    };
    ESP_ERROR_CHECK(tinyusb_driver_install(&tusb_cfg));
    ESP_LOGI(TAG, "TinyUSB HID Gamepad initialized");

    uint32_t last_buttons = 0;
    while (1) {
        uint32_t buttons = (gpio_get_level(BTN_GPIO) == 0 ? (1U << 0) : 0U);
        if (buttons != last_buttons) {
            last_buttons = buttons;
            send_gamepad_buttons(buttons);
            ESP_LOGI(TAG, "Buttons mask: 0x%08lX", (unsigned long)buttons);
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}