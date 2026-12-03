#pragma once

#include "freertos/FreeRTOS.h"
#include "driver/gpio.h"  
#include <cstdint>
#include <atomic>

class Button
{
private:
    std::atomic<bool> on{false};
    gpio_num_t pin;
    static constexpr uint32_t TIMEOUT_MS = 30000;
    std::atomic<TickType_t> lastPress{0};

    void onClick();

public:
    Button(gpio_num_t pin); 
    bool isOn();
};