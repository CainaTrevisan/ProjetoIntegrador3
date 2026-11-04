
#include <stdio.h>
#include "driver/i2c_master.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define I2C_PORT I2C_NUM_0
#define SDA_GPIO GPIO_NUM_18
#define SCL_GPIO GPIO_NUM_19
#define BMP_ADDR 0x76  // Try 0x77 if needed

static i2c_master_dev_handle_t bmp;

static esp_err_t read_reg(uint8_t reg, uint8_t *data, size_t len)
{
    return i2c_master_transmit_receive(bmp, &reg, 1, data, len, -1);
}

static esp_err_t write_reg(uint8_t reg, uint8_t value)
{
    uint8_t buf[2] = {reg, value};
    return i2c_master_transmit(bmp, buf, sizeof(buf), -1);
}

void app_main(void)
{
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port = I2C_PORT,
        .sda_io_num = SDA_GPIO,
        .scl_io_num = SCL_GPIO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    i2c_master_bus_handle_t bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_cfg, &bus));

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = BMP_ADDR,
        .scl_speed_hz = 100000,
    };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &dev_cfg, &bmp));

    uint8_t id;
    ESP_ERROR_CHECK(read_reg(0xD0, &id, 1));
    if (id != 0x58) { // BMP280 chip ID
        printf("Unexpected chip ID: 0x%02X (check address/wiring)\n", id);
        return;
    }

    // Read 24 bytes of factory calibration data, registers 0x88–0x9F.
    uint8_t c[24];
    ESP_ERROR_CHECK(read_reg(0x88, c, sizeof(c)));

    // Little-endian calibration coefficients.
    uint16_t dig_T1 = c[0] | (c[1] << 8);
    int16_t  dig_T2 = (int16_t)(c[2] | (c[3] << 8));
    int16_t  dig_T3 = (int16_t)(c[4] | (c[5] << 8));
    uint16_t dig_P1 = c[6] | (c[7] << 8);
    int16_t  dig_P2 = (int16_t)(c[8] | (c[9] << 8));
    int16_t  dig_P3 = (int16_t)(c[10] | (c[11] << 8));
    int16_t  dig_P4 = (int16_t)(c[12] | (c[13] << 8));
    int16_t  dig_P5 = (int16_t)(c[14] | (c[15] << 8));
    int16_t  dig_P6 = (int16_t)(c[16] | (c[17] << 8));
    int16_t  dig_P7 = (int16_t)(c[18] | (c[19] << 8));
    int16_t  dig_P8 = (int16_t)(c[20] | (c[21] << 8));
    int16_t  dig_P9 = (int16_t)(c[22] | (c[23] << 8));

    // x1/x2 are the compensation intermediates specified by Bosch.
    int32_t t_fine = 0;

    while (1) {
        // Configure: temperature ×1, pressure ×1; normal mode.
        ESP_ERROR_CHECK(write_reg(0xF4, 0x27));
        vTaskDelay(pdMS_TO_TICKS(100));

        uint8_t raw[6];
        ESP_ERROR_CHECK(read_reg(0xF7, raw, sizeof(raw)));

        int32_t adc_P = ((int32_t)raw[0] << 12) |
                        ((int32_t)raw[1] << 4) |
                        (raw[2] >> 4);
        int32_t adc_T = ((int32_t)raw[3] << 12) |
                        ((int32_t)raw[4] << 4) |
                        (raw[5] >> 4);

        int32_t var1 = ((((adc_T >> 3) - ((int32_t)dig_T1 << 1))) *
                        (int32_t)dig_T2) >> 11;
        int32_t var2 = (((((adc_T >> 4) - (int32_t)dig_T1) *
                          ((adc_T >> 4) - (int32_t)dig_T1)) >> 12) *
                        (int32_t)dig_T3) >> 14;
        t_fine = var1 + var2;

        float temp_c = (t_fine * 5 + 128) / 25600.0f;

        // Bosch pressure compensation; result is in Pa.
        double pvar1 = (double)t_fine / 2.0 - 64000.0;
        double pvar2 = pvar1 * pvar1 * dig_P6 / 32768.0;
        pvar2 += pvar1 * dig_P5 * 2.0;
        pvar2 = pvar2 / 4.0 + dig_P4 * 65536.0;
        pvar1 = (dig_P3 * pvar1 * pvar1 / 524288.0 +
                 dig_P2 * pvar1) / 524288.0;
        pvar1 = (1.0 + pvar1 / 32768.0) * dig_P1;

        double pressure_pa = 0;
        if (pvar1 != 0) {
            double p = 1048576.0 - adc_P;
            p = (p - pvar2 / 4096.0) * 6250.0 / pvar1;
            pvar1 = dig_P9 * p * p / 2147483648.0;
            pvar2 = p * dig_P8 / 32768.0;
            pressure_pa = p + (pvar1 + pvar2 + dig_P7) / 16.0;
        }

        printf("Temperature: %.2f C, Pressure: %.2f hPa\n",
               temp_c, pressure_pa / 100.0);

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
