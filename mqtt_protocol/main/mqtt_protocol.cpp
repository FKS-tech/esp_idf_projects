#include <stdio.h>
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define BUTTON_PIN GPIO_NUM_4
#define LED_PIN GPIO_NUM_2

// Variável global controlando o estado do LED
volatile bool led_state = false;

// Função chamada automaticamente quando o botão é pressionado
static void IRAM_ATTR button_isr_handler(void* arg)
{
    led_state = !led_state; // inverte estado
    gpio_set_level(LED_PIN, led_state ? 1 : 0);
}

// Tarefa opcional para mostrar o estado no terminal
void print_task(void* arg)
{
    while (true) {
        printf("LED %s\n", led_state ? "LIGADO" : "DESLIGADO");
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

extern "C" void app_main(void)
{
    // Configura LED como saída
    gpio_config_t led_conf = {
        .pin_bit_mask = (1ULL << LED_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&led_conf);
    gpio_set_level(LED_PIN, 0);

    // Configura botão como entrada com pull-up e interrupção na borda de descida
    gpio_config_t btn_conf = {
        .pin_bit_mask = (1ULL << BUTTON_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE // quando o botão é pressionado (nível baixo)
    };
    gpio_config(&btn_conf);

    // Instala o serviço de interrupção
    gpio_install_isr_service(0);
    gpio_isr_handler_add(BUTTON_PIN, button_isr_handler, NULL);

    // Cria uma tarefa para mostrar o estado no console
    xTaskCreate(print_task, "print_task", 2048, NULL, 5, NULL);
}

