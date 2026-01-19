#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_log.h"

#define BTN_PIN 0
#define LED_GREEN 18
#define LED_YELLOW 17
#define LED_RED 16

static const char *TAG = "Traffic Light Started";

enum Traffic_Light { DAY = 1, NIGHT = 0 } traffic_light = DAY;
enum Day_State { GREEN =LED_GREEN, YELLOW=LED_YELLOW, RED=LED_RED } day_state = GREEN;
enum Day_Time { tGREEN = 3000, tYELLO = 1000, tRED = 1000, tNight = 1000 };
static bool wasOn = false;

static portMUX_TYPE mux                   = portMUX_INITIALIZER_UNLOCKED;
static const uint64_t debounce_delay_us    = 500;
static volatile uint64_t lastInterruptTime = 0;
static volatile bool btn_triggered         = false; 

static void IRAM_ATTR btn_pressed_hdlr(void *arg) {
    uint64_t currentTime = esp_timer_get_time();

    portENTER_CRITICAL_ISR(&mux);
    if (currentTime-lastInterruptTime>debounce_delay_us) {
        btn_triggered = true;        
        lastInterruptTime = currentTime;
    }
    portEXIT_CRITICAL_ISR(&mux);
}

void setup() {
    gpio_config_t green_conf = {
        .pin_bit_mask = 1ULL << LED_GREEN,
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE
    };
    gpio_config_t yellow_conf = {
        .pin_bit_mask = 1ULL << LED_YELLOW,
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE
    };
    gpio_config_t red_conf = {
        .pin_bit_mask = 1ULL << LED_RED,
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE
    };

    gpio_config_t btn1_config = {
        .pin_bit_mask = 1ULL << BTN_PIN,
        .mode         = GPIO_MODE_INPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_NEGEDGE
    };

    gpio_config(&green_conf);
    gpio_config(&yellow_conf);
    gpio_config(&red_conf);
    gpio_config(&btn1_config);

    gpio_install_isr_service(ESP_INTR_FLAG_IRAM);
    gpio_isr_handler_add(BTN_PIN, btn_pressed_hdlr, NULL);
    ESP_LOGI(TAG, "Button + LEDs initialized");
}

void app_main() {
    setup();
    while (true) {

        portENTER_CRITICAL_ISR(&mux);
        if (btn_triggered) {
            btn_triggered = false;     
            if (traffic_light==DAY) 
                traffic_light = NIGHT;
            else {
                traffic_light = DAY;
                day_state = GREEN;
            }
        }
        portEXIT_CRITICAL_ISR(&mux); 
        
        if (traffic_light ==DAY) {
            ESP_LOGI(TAG, "Is DAY ");
            switch(day_state) {
                case GREEN:
                    gpio_set_level(LED_GREEN, 1);
                    gpio_set_level(LED_YELLOW, 0);
                    gpio_set_level(LED_RED, 0);
                    vTaskDelay(pdMS_TO_TICKS(tGREEN));
                    day_state = YELLOW;
                    break;
                case YELLOW:
                    gpio_set_level(LED_GREEN, 0);
                    gpio_set_level(LED_YELLOW, 1);
                    gpio_set_level(LED_RED, 0);
                    vTaskDelay(pdMS_TO_TICKS(tYELLO));
                    day_state = RED;
                    break;
                case RED:
                    gpio_set_level(LED_GREEN, 0);
                    gpio_set_level(LED_YELLOW, 0);
                    gpio_set_level(LED_RED, 1);
                    vTaskDelay(pdMS_TO_TICKS(tRED));
                    day_state = GREEN;
                    break;
            }
        } else {
            ESP_LOGI(TAG, "Is NIGHT");
            if (wasOn) {
                gpio_set_level(LED_GREEN, 0);
                gpio_set_level(LED_YELLOW, 0);
                gpio_set_level(LED_RED, 0);
                vTaskDelay(pdMS_TO_TICKS(tNight));                
            } else {
                gpio_set_level(LED_GREEN, 0);
                gpio_set_level(LED_YELLOW, 1);
                gpio_set_level(LED_RED, 0);
                vTaskDelay(pdMS_TO_TICKS(tNight));                
            }
            wasOn = !wasOn;
        }
    }
}