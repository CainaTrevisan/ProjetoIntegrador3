#ifndef BUTTON_H
#define BUTTON_H

#pragma once

#include "freertos/FreeRTOS.h"
#include "driver/gpio.h"  
#include <cstdint>

class Button
{
private:
    bool on;
    gpio_num_t pin;
    static constexpr uint32_t TIMEOUT_MS = 30000;
    TickType_t lastPress;

    static void onClick(void *buttonHandle, void *usrData);

public:
    Button(gpio_num_t pin) : pin(pin) {}
    void init();
    bool isOn();

};

#endif