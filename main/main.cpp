extern "C" 
{
    #include "driver/i2c_master.h"
    #include "driver/gpio.h"
    #include <stdio.h>
    #include "esp_err.h"
    #include "esp_log.h"
    #include "freertos/FreeRTOS.h"
    #include "freertos/task.h"    
    #include "esp_lvgl_port.h"
    #include "lvgl.h"
    #include "displaySSD1306.h"    
}

#include "cSMP3011.h"
#include "CBMP280.h"
#include "button.h"
#include "buzzer.h"
#include "CGlobalResources.h"

#define LED_PIN  gpio_num_t::GPIO_NUM_16  

#define P1_MAX_PSI     1.0f
#define P2_MAX_PSI    14.0f
#define TEMP_MAX_C    40.0f
#define P_HYST         0.2f
#define T_HYST         0.2f

//  PROTOTYPES
void sensorSMP3011Task (void *pvParameters);
void sensorBMP280Task  (void *pvParameters);
void statusLedTask     (void *pvParameters);

/**
 * @brief Entry point of the application.
 *
 * This function configures the I2C master mode and scans the bus for devices.
 * The bus is configured to use GPIO 5 for SDA and GPIO 4 for SCL, and the
 * clock speed is set to 100000 Hz. The scan starts from address 1 and goes
 * to address 126 (inclusive). If a device is found at an address, a message
 * is printed to the console with the address of the device.
 */

static void updateAlarm(bool on, cSMP3011 &smp, CBMP280 &bmp, Buzzer &buzzer)
{
    static bool alarm = false;

    float p = alarm ? P_HYST : 0.0f;
    float t = alarm ? T_HYST : 0.0f;

    alarm = on && (smp.getPressure()    > P1_MAX_PSI - p ||
                   bmp.getPressure()    > P2_MAX_PSI - p ||
                   smp.getTemperature() > TEMP_MAX_C - t ||
                   bmp.getTemperature() > TEMP_MAX_C - t);

    buzzer.set(alarm);
}

static lv_obj_t *createLabel(lv_obj_t *parent, lv_coord_t y)
{
    lv_obj_t *lbl = lv_label_create(parent);
    lv_label_set_text(lbl, "");                 // filled in by the main loop
    lv_obj_set_width(lbl, LCD_H_RES);
    lv_obj_align(lbl, LV_ALIGN_TOP_MID, 0, y);  // replaces the extra set_y()
    return lbl;
}

extern "C" void app_main() 
{
    //------------------------------------------------
    // Initialization
    //------------------------------------------------
    CI2C      i2c;
    cSMP3011  smp(i2c);
    CBMP280   bmp(i2c);
    Button    button(gpio_num_t::GPIO_NUM_25);
    Buzzer    buzzer(gpio_num_t::GPIO_NUM_26);

    //------------------------------------------------
    // Status LED
    //------------------------------------------------
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);
    xTaskCreate(statusLedTask, "statusLedTask", 4096, NULL, 1, NULL);

    //------------------------------------------------
    // LVGL
    //------------------------------------------------
    displayInit();
    
    //------------------------------------------------
    // Create Labels
    //------------------------------------------------
    lvgl_port_lock(portMAX_DELAY);
    lv_obj_t *scr = lv_disp_get_scr_act(NULL);
        
    lv_obj_t *lblPressure     = createLabel(scr, 0);
    lv_obj_t *lblTemperature  = createLabel(scr, 16);
    lv_obj_t *lblPressure2    = createLabel(scr, 32);
    lv_obj_t *lblTemperature2 = createLabel(scr, 48);

    lv_obj_t *lblOff = lv_label_create(scr);
    lv_label_set_text(lblOff, "OFF");
    lv_obj_center(lblOff);
    lv_obj_add_flag(lblOff, LV_OBJ_FLAG_HIDDEN);
    lvgl_port_unlock();

    while(1)
    {
        bool on = button.isOn();
        if (on) {
            smp.poll();
            bmp.poll();
        }
        updateAlarm(on, smp, bmp, buzzer);

        lv_obj_t *readings[] = {lblPressure, lblTemperature, lblPressure2, lblTemperature2};

        lvgl_port_lock(0);

        for (lv_obj_t *lbl : readings) {
            if (on) lv_obj_clear_flag(lbl, LV_OBJ_FLAG_HIDDEN);
            else    lv_obj_add_flag(lbl, LV_OBJ_FLAG_HIDDEN);
        }

        if (on) {
            lv_obj_add_flag(lblOff, LV_OBJ_FLAG_HIDDEN);
            lv_label_set_text_fmt(lblPressure,     "P1: %5.1f PSI", smp.getPressure());
            lv_label_set_text_fmt(lblTemperature,  "T1: %3.0f oC",  smp.getTemperature());
            lv_label_set_text_fmt(lblPressure2,    "P2: %5.1f PSI", bmp.getPressure());
            lv_label_set_text_fmt(lblTemperature2, "T2: %3.0f oC",  bmp.getTemperature());
        } else {
            lv_obj_clear_flag(lblOff, LV_OBJ_FLAG_HIDDEN);
        }

        lvgl_port_unlock();
        vTaskDelay(pdMS_TO_TICKS(100));
    }    
}

void statusLedTask(void *pvParameters) 
{
    while(1)
    {
        gpio_set_level(LED_PIN, 1);
        vTaskDelay(250/portTICK_PERIOD_MS);
        gpio_set_level(LED_PIN, 0);
        vTaskDelay(250/portTICK_PERIOD_MS);
    }
}   