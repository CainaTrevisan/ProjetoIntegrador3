#pragma once

#include <cstdint>
#include "driver/gpio.h"
#include "driver/i2c_master.h"

class CI2C
{
public:
    CI2C(gpio_num_t sda, gpio_num_t scl);
    bool transmit (uint8_t address, uint8_t *buffer, uint32_t length);
    bool receive  (uint8_t address, uint8_t *buffer, uint32_t length);
private:
    gpio_num_t sda;
    gpio_num_t scl;
    i2c_master_bus_handle_t bus = NULL;    
};