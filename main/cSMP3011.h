#pragma once

#include "CI2C.h"

class cSMP3011
{
private:
    float pressure;
    float temperature;
    CI2C &i2c;

public:
    cSMP3011(CI2C &i2c);
    void poll();
    float getPressure();
    float getTemperature();
};