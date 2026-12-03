#include "Button.h"
#include "esp_err.h"
#include "iot_button.h"
#include "button_gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

Button::Button(gpio_num_t pin) : pin(pin) {
    button_config_t btnCfg = {};

    button_gpio_config_t gpioCfg = {};
    gpioCfg.gpio_num     = pin;
    gpioCfg.active_level = 0;

    button_handle_t handle = NULL;
    ESP_ERROR_CHECK(iot_button_new_gpio_device(&btnCfg, &gpioCfg, &handle));
    ESP_ERROR_CHECK(iot_button_register_cb(handle, BUTTON_SINGLE_CLICK, NULL, onClick, this));
}

bool Button::isOn()
{
    if (!on) return false;
    TickType_t last = lastPress;
    return (xTaskGetTickCount() - last) < pdMS_TO_TICKS(TIMEOUT_MS);
}

void Button::onClick(void *buttonHandle, void *usrData)
{
    Button *self = static_cast<Button *>(usrData);
    bool turnOn = !self->isOn();
    self->lastPress = xTaskGetTickCount();
    self->on = turnOn;
}