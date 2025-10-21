#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "mqtt_client.h"
#include "driver/gpio.h"

#define LED_PIN GPIO_NUM_2
#define WIFI_SSID "CASA_NOVA"
#define WIFI_PASS "casanova2020"

#define MQTT_TOPIC "projeto_patrick_felipe/esp/comando/led"

static const char *TAG = "MQTT_SUB";

static EventGroupHandle_t wifi_event_group;
#define WIFI_CONNECTED_BIT BIT0

// Handler de eventos Wi-Fi e IP
static void wifi_event_handler(void* arg, esp_event_base_t event_base,
                               int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT) {
        if (event_id == WIFI_EVENT_STA_START) {
            ESP_LOGI(TAG, "Iniciando conexão Wi-Fi com: %s", WIFI_SSID);
            esp_wifi_connect();
        } else if (event_id == WIFI_EVENT_STA_DISCONNECTED) {
            wifi_event_sta_disconnected_t* disconnect = (wifi_event_sta_disconnected_t*) event_data;
            ESP_LOGE(TAG, "Falha na conexão Wi-Fi! Razão: %d", disconnect->reason);
            esp_wifi_connect();
            xEventGroupClearBits(wifi_event_group, WIFI_CONNECTED_BIT);
        }
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "Wi-Fi conectado, IP: " IPSTR, IP2STR(&event->ip_info.ip));
        xEventGroupSetBits(wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

void wifi_init(void)
{
    wifi_event_group = xEventGroupCreate();

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_t* sta_netif = esp_netif_create_default_wifi_sta();
    assert(sta_netif);

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    // Registrar handlers ANTES de iniciar o Wi-Fi
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASS,
        },
    };

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "Wi-Fi inicializado, tentando conectar em: %s", WIFI_SSID);

    // Esperar com timeout de 10 segundos
    EventBits_t bits = xEventGroupWaitBits(wifi_event_group,
                        WIFI_CONNECTED_BIT,
                        pdFALSE,
                        pdTRUE,
                        pdMS_TO_TICKS(10000));

    if (!(bits & WIFI_CONNECTED_BIT)) {
        ESP_LOGE(TAG, "Falha ao conectar ao Wi-Fi (timeout)");
        return;
    }

    ESP_LOGI(TAG, "Conexão Wi-Fi estabelecida com sucesso.");
}

static esp_err_t mqtt_event_handler_cb(esp_mqtt_event_handle_t event)
{
    esp_mqtt_client_handle_t client = event->client;

    switch (event->event_id)
    {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT conectado");
        esp_mqtt_client_subscribe(client, MQTT_TOPIC, 0);
        break;

    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGI(TAG, "MQTT desconectado");
        break;

    case MQTT_EVENT_DATA:
    {
        size_t len = event->data_len;
        char payload[64];
        if (len >= sizeof(payload)) len = sizeof(payload) - 1;
        memcpy(payload, event->data, len);
        payload[len] = '\0';

        ESP_LOGI(TAG, "Mensagem recebida [topic=%.*s]: %s",
                event->topic_len, event->topic, payload);

        if (strcmp(payload, "ligar_led") == 0) {
            gpio_set_level(LED_PIN, 1);
            ESP_LOGI(TAG, "LED ligado");
        } else if (strcmp(payload, "desligar_led") == 0) {
            gpio_set_level(LED_PIN, 0);
            ESP_LOGI(TAG, "LED desligado");
        }
        break;
    }

    default:
        break;
    }
    return ESP_OK;
}

static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    mqtt_event_handler_cb(event_data);
}

void mqtt_app_start(void)
{
    ESP_LOGI(TAG, "Iniciando cliente MQTT...");

    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.hostname = "test.mosquitto.org",
        .broker.address.port = 1883,
        .broker.address.transport = MQTT_TRANSPORT_OVER_TCP,
    };

    esp_mqtt_client_handle_t client = esp_mqtt_client_init(&mqtt_cfg);
    if (client == NULL) {
        ESP_LOGE(TAG, "Falha ao criar cliente MQTT");
        return;
    }

    esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, mqtt_event_handler, client);

    esp_err_t err = esp_mqtt_client_start(client);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Falha ao iniciar cliente MQTT: %s", esp_err_to_name(err));
        return;
    }

    ESP_LOGI(TAG, "Cliente MQTT iniciado com sucesso.");
}

void app_main(void)
{
    // Inicializar NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Conectar ao Wi-Fi
    wifi_init();

    // Configurar LED
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);
    gpio_set_level(LED_PIN, 0); // Iniciar desligado

    // Iniciar MQTT
    mqtt_app_start();

    // Manter a aplicação viva
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}