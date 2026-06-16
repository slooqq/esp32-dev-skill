/* Ejemplo minimo: lectura DHT11 con RMT en ESP32-S3
   Copiar a un proyecto ESP-IDF con:
   - driver, log, freertos en REQUIRES
   - GPIO14 conectado a DHT11 DATA con pull-up 4.7k */

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/rmt_rx.h"
#include "esp_log.h"
#include "rom/ets_sys.h"

#define DHT_GPIO     14
#define RMT_RES_HZ   1000000
#define RMT_BUF_SZ   128

static const char *TAG = "DHT11";
static rmt_channel_handle_t s_chan = NULL;
static QueueHandle_t s_queue = NULL;

static bool rmt_done(rmt_channel_handle_t ch, const rmt_rx_done_event_data_t *ed, void *arg) {
    BaseType_t woken = pdFALSE;
    xQueueSendFromISR(s_queue, ed, &woken);
    return woken;
}

void dht_init(void) {
    s_queue = xQueueCreate(1, sizeof(rmt_rx_done_event_data_t));

    rmt_rx_channel_config_t cfg = {
        .gpio_num = DHT_GPIO,
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = RMT_RES_HZ,
        .mem_block_symbols = RMT_BUF_SZ,
    };
    rmt_new_rx_channel(&cfg, &s_chan);

    rmt_rx_event_callbacks_t cbs = { .on_recv_done = rmt_done };
    rmt_rx_register_event_callbacks(s_chan, &cbs, NULL);
    rmt_enable(s_chan);
}

void dht_start_signal(void) {
    gpio_config_t io = {
        .pin_bit_mask = (1ULL << DHT_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    gpio_config(&io);
    gpio_set_level(DHT_GPIO, 0);
    ets_delay_us(25000);
    gpio_set_level(DHT_GPIO, 1);
    ets_delay_us(40);
    io.mode = GPIO_MODE_INPUT;
    gpio_config(&io);
}

esp_err_t dht_read(float *temp, float *hum) {
    rmt_symbol_word_t buf[RMT_BUF_SZ];
    rmt_receive_config_t rx = { .signal_range_min_ns = 1000, .signal_range_max_ns = 32767000 };

    ESP_ERROR_CHECK(rmt_receive(s_chan, buf, sizeof(buf), &rx));
    dht_start_signal();

    rmt_rx_done_event_data_t ev;
    if (xQueueReceive(s_queue, &ev, pdMS_TO_TICKS(500)) != pdTRUE)
        return ESP_ERR_TIMEOUT;

    int n = ev.num_symbols;
    int start = -1;
    for (int i = 0; i < n; i++)
        if (buf[i].duration0 > 20000) { start = i; break; }
    if (start < 0) return ESP_ERR_INVALID_STATE;

    uint8_t raw[5] = {0};
    int bits = 0;
    for (int i = start + 2; i < n && bits < 40; i++) {
        uint16_t d0 = buf[i].duration0, d1 = buf[i].duration1;
        if (d0 >= 20 && d0 <= 80 && d1 >= 10 && d1 <= 120) {
            raw[bits / 8] <<= 1;
            if (d1 > 40) raw[bits / 8] |= 1;
            bits++;
        }
    }
    if (bits < 40) return ESP_ERR_INVALID_STATE;
    if (raw[0] + raw[1] + raw[2] + raw[3] != raw[4])
        return ESP_ERR_INVALID_CRC;

    *hum = (float)raw[0];
    *temp = (float)(raw[2] & 0x7F);
    if (raw[2] & 0x80) *temp = -*temp;
    return ESP_OK;
}

void app_main(void) {
    dht_init();
    float t, h;
    while (1) {
        if (dht_read(&t, &h) == ESP_OK)
            ESP_LOGI(TAG, "T=%.1f C H=%.1f%%", t, h);
        else
            ESP_LOGE(TAG, "Error leyendo DHT11");
        vTaskDelay(pdMS_TO_TICKS(3000));
    }
}
