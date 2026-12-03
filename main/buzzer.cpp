#include "Buzzer.h"

Buzzer::Buzzer(gpio_num_t pin) : pin(pin)
{
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
    set(false);
}

void Buzzer::set(bool active) {
    gpio_set_level(pin, active ? 1 : 0);
}
