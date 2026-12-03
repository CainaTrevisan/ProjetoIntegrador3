#pragma once

#include <cstdint>
#include "CI2C.h"

typedef int32_t BMP280_S32_t;

class CBMP280 
{
private:
    float temperature;
    float pressure;
    uint32_t sampleID = 0;

    uint16_t dig_T1;
    int16_t  dig_T2;
    int16_t  dig_T3; 
    uint16_t dig_P1;
    int16_t  dig_P2;
    int16_t  dig_P3;
    int16_t  dig_P4;
    int16_t  dig_P5;
    int16_t  dig_P6;
    int16_t  dig_P7;
    int16_t  dig_P8;
    int16_t  dig_P9;
    BMP280_S32_t t_fine = 0;

public:
    CBMP280(CI2C &i2c);
    float getTemperature();
    float getPressure();
    void poll();

private:
    CI2C &i2c;
    double compensate_T_double(BMP280_S32_t adc_T);
    double compensate_P_double(BMP280_S32_t adc_P);
};