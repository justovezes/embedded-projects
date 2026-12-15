#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "SENSOR_SYSTEM";

#define PIR_PIN         GPIO_NUM_23
#define LED_1_PIN       GPIO_NUM_22
#define LED_2_PIN       GPIO_NUM_21
#define BUZZER_PIN      GPIO_NUM_19
#define LDR_DO_PIN      GPIO_NUM_18

#define LDR_DARK_LEVEL 1

#define PIR_STABILIZATION_TIME 60000
#define READ_INTERVAL          500

void configure_pins(void)
{
    gpio_config_t outputs = {
        .pin_bit_mask = (1ULL << LED_1_PIN) |
                        (1ULL << LED_2_PIN) |
                        (1ULL << BUZZER_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    gpio_config(&outputs);

    gpio_config_t inputs = {
        .pin_bit_mask = (1ULL << PIR_PIN) |
                        (1ULL << LDR_DO_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    gpio_config(&inputs);

    gpio_set_level(LED_1_PIN, 0);
    gpio_set_level(LED_2_PIN, 0);
    gpio_set_level(BUZZER_PIN, 0);
}

void turn_off_alarm(void)
{
    gpio_set_level(LED_2_PIN, 0);
    gpio_set_level(BUZZER_PIN, 0);
}

void turn_on_alarm(void)
{
    gpio_set_level(LED_2_PIN, 1);
    gpio_set_level(BUZZER_PIN, 1);
}

void app_main(void)
{
    configure_pins();

    ESP_LOGI(TAG, "System started.");
    ESP_LOGW(TAG, "Waiting for PIR stabilization (60 seconds)...");

    turn_off_alarm();

    vTaskDelay(pdMS_TO_TICKS(PIR_STABILIZATION_TIME));

    ESP_LOGI(TAG, "PIR stabilized. Monitoring started.");

    while (1) {

        int motion = gpio_get_level(PIR_PIN);
        int ldr = gpio_get_level(LDR_DO_PIN);

        int dark = (ldr == LDR_DARK_LEVEL);

        if (dark) {
          gpio_set_level(LED_1_PIN, 1);
        }
        else {
          gpio_set_level(LED_1_PIN, 0);
        }

        ESP_LOGI(TAG,
                 "PIR: %d | LDR: %d | Dark: %d",
                 motion, ldr, dark);

        if (motion == 1 && dark == 1) {

            ESP_LOGI(TAG, "MOTION DETECTED IN THE DARK!");
            turn_on_alarm();

        } else {

            turn_off_alarm();

        }

        vTaskDelay(pdMS_TO_TICKS(READ_INTERVAL));
    }
}
