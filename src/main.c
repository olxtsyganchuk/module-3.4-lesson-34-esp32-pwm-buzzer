#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_timer.h"
#include "esp_err.h"
#include "esp_log.h"

#define BUZZER_PIN      GPIO_NUM_15
#define TICK_TIME_US    50000

#define REST  0
#define C4    262
#define D4    294
#define E4    330
#define G4    392

static const char *TAG = "buzzer";


// Масив нот
static const int notes[] = {
    E4, REST, E4, REST, E4, REST,
    E4, REST, E4, REST, E4, REST,
    E4, REST, G4, REST, C4, REST, D4, REST, E4, REST
};

// Тривалість кожної ноти в тіках
static const int durations[] = {
    5, 1, 5, 1, 10, 2,
    5, 1, 5, 1, 10, 2,
    5, 1, 5, 1, 7, 1, 3, 1, 14, 10
};

// Кількість нот у мелодії
static const int melody_length = sizeof(notes) / sizeof(notes[0]);

static int current_note = 0;
static int tick_count = 0;


// Відтворення ноти
static void play_note(int freq)
{
    if (freq == REST) {
        ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0));
        ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0));
    } else {
        ESP_ERROR_CHECK(ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, freq));
        ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 512));
        ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0));
    }
}


// Callback таймера мелодії
static void timer_callback(void *arg)
{
    if (tick_count == 0) {
        play_note(notes[current_note]);
        ESP_LOGI(TAG, "Грає нота #%d: %d Гц",
                 current_note, notes[current_note]);
    }

    tick_count++;

    if (tick_count >= durations[current_note]) {
        tick_count = 0;
        current_note++;

        if (current_note >= melody_length) {
            current_note = 0;
        }
    }
}


// Налаштування PWM
static void setup_pwm(void)
{
    ledc_timer_config_t timer_config = {
        .speed_mode       = LEDC_LOW_SPEED_MODE,
        .duty_resolution  = LEDC_TIMER_10_BIT,
        .timer_num        = LEDC_TIMER_0,
        .freq_hz          = E4,
        .clk_cfg          = LEDC_AUTO_CLK
    };

    ESP_ERROR_CHECK(ledc_timer_config(&timer_config));

    ledc_channel_config_t channel_config = {
        .speed_mode  = LEDC_LOW_SPEED_MODE,
        .channel     = LEDC_CHANNEL_0,
        .timer_sel   = LEDC_TIMER_0,
        .intr_type   = LEDC_INTR_DISABLE,
        .gpio_num    = BUZZER_PIN,
        .duty        = 0,
        .hpoint      = 0
    };

    ESP_ERROR_CHECK(ledc_channel_config(&channel_config));
}


// Створення та запуск таймера
static void setup_timer(void)
{
    esp_timer_create_args_t timer_args = {
        .callback = timer_callback,
        .name = "buzzer_timer"
    };

    esp_timer_handle_t timer;

    ESP_ERROR_CHECK(esp_timer_create(&timer_args, &timer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(timer, TICK_TIME_US));
}


// Головна функція
void app_main(void)
{
    setup_pwm();
    setup_timer();
}