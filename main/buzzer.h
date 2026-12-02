#ifndef BUZZER_H
#define BUZZER_H

#pragma once

#include "driver/gpio.h"

class Buzzer
{
public:
    Buzzer(gpio_num_t pin) : pin(pin) {}
    void init();
    void set(bool active);

private:
    gpio_num_t pin;
};

#endif 