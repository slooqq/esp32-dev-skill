/* Ejemplo minimo: cliente HTTPS con cJSON para Open-Meteo
   Copiar a un proyecto ESP-IDF con:
   - esp_http_client, esp_crt_bundle, json en REQUIRES
   - CONFIG_MBEDTLS_CERTIFICATE_BUNDLE=y */

#include <string.h>
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "esp_log.h"
#include "cJSON.h"

static const char *TAG = "HTTP";

static esp_err_t http_get(const char *url, char *buf, int sz) {
    esp_http_client_config_t cfg = {
        .url = url, .timeout_ms = 10000,
        .crt_bundle_attach = esp_crt_bundle_attach,
    };
    esp_http_client_handle_t c = esp_http_client_init(&cfg);
    esp_err_t err = esp_http_client_open(c, 0);
    if (err) { esp_http_client_cleanup(c); return err; }
    esp_http_client_fetch_headers(c);
    int status = esp_http_client_get_status_code(c);

    int total = 0;
    while (total < sz - 1) {
        int r = esp_http_client_read(c, buf + total, sz - 1 - total);
        if (r <= 0) break;
        total += r;
    }
    buf[total] = '\0';
    esp_http_client_close(c);
    esp_http_client_cleanup(c);
    return (status == 200) ? ESP_OK : ESP_FAIL;
}

void app_main(void) {
    char buf[2048];
    esp_err_t err = http_get(
        "https://api.open-meteo.com/v1/forecast"
        "?latitude=-3.268&longitude=-79.962"
        "&current=temperature_2m,relative_humidity_2m,weather_code"
        "&timezone=auto",
        buf, sizeof(buf));

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error HTTP");
        return;
    }

    cJSON *root = cJSON_Parse(buf);
    if (!root) { ESP_LOGE(TAG, "Error JSON"); return; }

    cJSON *cur = cJSON_GetObjectItem(root, "current");
    cJSON *temp = cJSON_GetObjectItem(cur, "temperature_2m");
    cJSON *hum = cJSON_GetObjectItem(cur, "relative_humidity_2m");

    ESP_LOGI(TAG, "Temperatura: %.1f C", temp->valuedouble);
    ESP_LOGI(TAG, "Humedad: %.0f%%", hum->valuedouble);

    cJSON_Delete(root);
}
