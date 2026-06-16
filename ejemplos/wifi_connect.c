/* Ejemplo minimo: conexion WiFi con reconexion automatica
   Copiar a un proyecto ESP-IDF con:
   - esp_wifi, esp_event, esp_netif, nvs_flash, lwip en REQUIRES */

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "nvs_flash.h"

#define WIFI_SSID "mi_red"
#define WIFI_PASS "mi_password"
#define WIFI_TIMEOUT_MS 10000
#define WIFI_CONNECTED BIT0
#define WIFI_FAILED    BIT1

static const char *TAG = "WIFI";
static EventGroupHandle_t evg;
static bool connected = false;

static void handler(void *arg, esp_event_base_t base, int32_t id, void *data) {
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        connected = false;
        ESP_LOGW(TAG, "Desconectado, reconectando...");
        esp_wifi_connect();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *ev = (ip_event_got_ip_t *)data;
        ESP_LOGI(TAG, "IP: " IPSTR, IP2STR(&ev->ip_info.ip));
        connected = true;
        xEventGroupSetBits(evg, WIFI_CONNECTED);
    }
}

void wifi_init(void) {
    evg = xEventGroupCreate();
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();
    esp_wifi_init(&WIFI_INIT_CONFIG_DEFAULT());

    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &handler, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &handler, NULL);

    wifi_config_t cfg = { .sta = { .threshold.authmode = WIFI_AUTH_WPA_PSK } };
    strncpy((char *)cfg.sta.ssid, WIFI_SSID, 31);
    strncpy((char *)cfg.sta.password, WIFI_PASS, 63);

    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(WIFI_IF_STA, &cfg);
    esp_wifi_start();
}

bool wifi_wait_connect(void) {
    EventBits_t bits = xEventGroupWaitBits(evg, WIFI_CONNECTED, pdFALSE, pdFALSE,
                                           pdMS_TO_TICKS(WIFI_TIMEOUT_MS));
    return (bits & WIFI_CONNECTED) != 0;
}

bool wifi_is_connected(void) { return connected; }

void app_main(void) {
    nvs_flash_init();
    wifi_init();
    if (wifi_wait_connect())
        ESP_LOGI(TAG, "WiFi conectado!");
    else
        ESP_LOGE(TAG, "WiFi no conectado");
}
