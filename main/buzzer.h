#pragma once

#include "driver/gpio.h"

class Buzzer
{
public:
    Buzzer(gpio_num_t pin);
    void set(bool active);

private:
    gpio_num_t pin;
};