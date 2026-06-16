/* Ejemplo minimo: Bot de Telegram con polling
   Copiar a un proyecto ESP-IDF con:
   - esp_http_client, esp_crt_bundle, json en REQUIRES
   - CONFIG_MBEDTLS_CERTIFICATE_BUNDLE=y */

#include <string.h>
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "esp_log.h"
#include "cJSON.h"

#define BOT_TOKEN "1234567890:ABCdefGHIjklmNOPqrstUVWxyz"
#define API_BASE  "https://api.telegram.org/bot" BOT_TOKEN

static const char *TAG = "BOT";
static int64_t last_id = 0;
static char chat_id[32] = "0";
static bool known = false;

static esp_err_t http_get(const char *url, char *buf, int sz) {
    esp_http_client_config_t cfg = {
        .url = url, .timeout_ms = 10000,
        .crt_bundle_attach = esp_crt_bundle_attach,
    };
    esp_http_client_handle_t c = esp_http_client_init(&cfg);
    esp_err_t err = esp_http_client_open(c, 0);
    if (err) { esp_http_client_cleanup(c); return err; }
    esp_http_client_fetch_headers(c);

    int total = 0;
    while (total < sz - 1) {
        int r = esp_http_client_read(c, buf + total, sz - 1 - total);
        if (r <= 0) break;
        total += r;
    }
    buf[total] = '\0';
    esp_http_client_close(c);
    esp_http_client_cleanup(c);
    return ESP_OK;
}

void bot_enviar(const char *texto) {
    if (!known) return;
    char url[512];
    snprintf(url, sizeof(url), "%s/sendMessage?chat_id=%s&text=%s",
             API_BASE, chat_id, texto);
    char resp[512];
    http_get(url, resp, sizeof(resp));
}

void bot_poll(void) {
    char url[256];
    snprintf(url, sizeof(url), "%s/getUpdates?offset=%lld&timeout=2",
             API_BASE, (long long)(last_id + 1));

    char *buf = malloc(4096);
    if (http_get(url, buf, 4096) != ESP_OK) { free(buf); return; }

    cJSON *root = cJSON_Parse(buf);
    free(buf);
    if (!root) return;

    cJSON *res = cJSON_GetObjectItem(root, "result");
    int n = cJSON_GetArraySize(res);
    for (int i = 0; i < n; i++) {
        cJSON *upd = cJSON_GetArrayItem(res, i);
        int64_t uid = (int64_t)cJSON_GetObjectItem(upd, "update_id")->valuedouble;
        if (uid > last_id) last_id = uid;

        cJSON *msg = cJSON_GetObjectItem(upd, "message");
        if (!msg) continue;
        cJSON *chat = cJSON_GetObjectItem(msg, "chat");
        cJSON *txt = cJSON_GetObjectItem(msg, "text");
        if (!chat || !txt) continue;

        int64_t cid = (int64_t)cJSON_GetObjectItem(chat, "id")->valuedouble;
        snprintf(chat_id, sizeof(chat_id), "%lld", (long long)cid);
        known = true;

        ESP_LOGI(TAG, "Mensaje: %s", txt->valuestring);
        if (strcmp(txt->valuestring, "/start") == 0)
            bot_enviar("Hola! Bot funcionando.");
        else
            bot_enviar("Comando no reconocido");
    }
    cJSON_Delete(root);
}

void app_main(void) {
    ESP_LOGI(TAG, "Bot iniciado");
    while (1) {
        bot_poll();
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
