#include "Button.h"
#include "esp_err.h"
#include "iot_button.h"
#include "button_gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

Button::Button(gpio_num_t pin) : pin(pin) {
    button_config_t btnCfg = {};

    button_gpio_config_t gpioCfg = {};
    gpioCfg.gpio_num = pin;
    gpioCfg.active_level = 0;

     button_cb_t callback = [](void *, void *self) {
        static_cast<Button *>(self)->onClick();
    };

    button_handle_t handle = NULL;
    ESP_ERROR_CHECK(iot_button_new_gpio_device(&btnCfg, &gpioCfg, &handle));
    ESP_ERROR_CHECK(iot_button_register_cb(handle, BUTTON_SINGLE_CLICK, NULL, callback, this));
}

bool Button::isOn()
{
    if (!on) return false;
    TickType_t last = lastPress;
    return (xTaskGetTickCount() - last) < pdMS_TO_TICKS(TIMEOUT_MS);
}

void Button::onClick()
{
    bool turnOn = !isOn();
    lastPress = xTaskGetTickCount();
    on = turnOn;
}