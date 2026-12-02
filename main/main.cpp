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
#include "CI2C.h"
#include "button.h"
#include "buzzer.h"


#define LED_PIN  gpio_num_t::GPIO_NUM_16  

//------------------------------------------------
// Limits
//------------------------------------------------
#define P1_MAX_PSI     1.0f
#define P2_MAX_PSI    14.0f
#define TEMP_MAX_C    40.0f

// HYSTERESIS
#define P_HYST         0.2f
#define T_HYST         0.2f

//  PROTOTYPE
void statusLedTask     (void *pvParameters);

// Alarm is a buzzer when limit is crossed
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

// Create LVGL Labels
static lv_obj_t *createMeasurementLabel(lv_obj_t *parent, lv_coord_t y)
{
    lv_obj_t *lbl = lv_label_create(parent);
    lv_label_set_text(lbl, "");             
    lv_obj_set_width(lbl, LCD_H_RES);
    lv_obj_align(lbl, LV_ALIGN_TOP_MID, 0, y);  
    return lbl;
}

static lv_obj_t *createOffLabel(lv_obj_t *parent) {
    lv_obj_t *lblOff = lv_label_create(parent);
    lv_label_set_text(lblOff, "OFF");
    lv_obj_center(lblOff);
    lv_obj_add_flag(lblOff, LV_OBJ_FLAG_HIDDEN);
    return lblOff;
}

extern "C" void app_main() 
{
    //------------------------------------------------
    // Initialization
    //------------------------------------------------
    CI2C      i2c(gpio_num_t::GPIO_NUM_33, gpio_num_t::GPIO_NUM_32);
    Button    button(gpio_num_t::GPIO_NUM_25);
    Buzzer    buzzer(gpio_num_t::GPIO_NUM_26);
    cSMP3011  smp(i2c);
    CBMP280   bmp(i2c);

    //------------------------------------------------
    // Status LED
    //------------------------------------------------
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);
    xTaskCreate(statusLedTask, "statusLedTask", 4096, NULL, 1, NULL);

    //------------------------------------------------
    // LVGL
    //------------------------------------------------
    displayInit();
    
    lvgl_port_lock(portMAX_DELAY);
    lv_obj_t *scr = lv_disp_get_scr_act(NULL);
    
    // Create Labels for Mode ON
    lv_obj_t *lblPressure     = createMeasurementLabel(scr, 0);
    lv_obj_t *lblTemperature  = createMeasurementLabel(scr, 16);
    lv_obj_t *lblPressure2    = createMeasurementLabel(scr, 32);
    lv_obj_t *lblTemperature2 = createMeasurementLabel(scr, 48);

    // Create label for Mode OFF
    lv_obj_t *lblOff = createOffLabel(scr);
    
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

        // Sets hidden flag for measurement labels when Mode is OFF 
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