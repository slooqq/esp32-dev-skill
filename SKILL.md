---
name: esp32-dev
description: "Guia completa de desarrollo ESP32 con ESP-IDF — proyectos, RMT, WiFi, HTTPS, Telegram Bot, FreeRTOS, flasheo y herramientas. Usar para tareas de ESP32."
---

# Guia ESP32 con ESP-IDF

## Contenido

- [Herramientas y entorno](#herramientas-y-entorno)
- [Estructura de un proyecto](#estructura-de-un-proyecto)
- [Como flashear el ESP32](#como-flashear-el-esp32)
- [Configuracion del hardware (sdkconfig)](#configuracion-del-hardware-sdkconfig)
- [RMT — Lectura de sensores 1-Wire (DHT11)](#rmt--lectura-de-sensores-1-wire-dht11)
- [GPIO — Pines, pull-ups y buenas practicas](#gpio--pines-pull-ups-y-buenas-practicas)
- [WiFi — Conexion y reconexion automatica](#wifi--conexion-y-reconexion-automatica)
- [HTTPS — Cliente HTTP con certificados](#https--cliente-http-con-certificados)
- [cJSON — Parseo de JSON](#cjson--parseo-de-json)
- [Bot de Telegram — Polling y teclado inline](#bot-de-telegram--polling-y-teclado-inline)
- [FreeRTOS — Tareas y arquitectura multinucleo](#freertos--tareas-y-arquitectura-multinucleo)
- [NTP — Sincronizacion de hora](#ntp--sincronizacion-de-hora)
- [PSRAM — Memoria externa](#psram--memoria-externa)
- [Errores comunes y soluciones](#errores-comunes-y-soluciones)
- [Pines seguros en ESP32-S3-CAM](#pines-seguros-en-esp32-s3-cam)
- [Ejemplos minimos](#ejemplos-minimos)

---

## Herramientas y entorno

### Instalacion de ESP-IDF

```
Windows:  C:\esp\esp-idf  (v5.3)
Linux:    ~/esp/esp-idf
MAC:      ~/esp/esp-idf
```

### Herramientas incluidas en ESP-IDF

| Herramienta | Uso |
|---|---|
| **idf.py** | CLI principal: build, flash, monitor, menuconfig |
| **esptool.py** | Graba el firmware al chip via puerto serie |
| **idf-monitor.py** | Monitor serial con color, decode de panic, GDB |
| **cmake** (3.24+) | Sistema de build |
| **ninja** (1.11+) | Build de alto rendimiento |
| **gcc xtensa-esp32s3-elf** | Toolchain cruzada para ESP32-S3 |
| **openocd-esp32** | Debug via JTAG |
| **ccache** | Cache de compilacion (acelera builds) |

### Otras herramientas utiles

| Herramienta | Uso |
|---|---|
| **PuTTY / screen** | Monitor serial alternativo |
| **TeraTerm** | Terminal serial con registro de log |
| **Wireshark** | Analisis de paquetes WiFi (debug) |
| **Postman / curl** | Pruebas de APIs REST (Telegram, Open-Meteo) |
| **git** | Control de versiones |

### Terminal ESP-IDF

En Windows, abrir una terminal ESP-IDF:

```cmd
C:\esp\esp-idf\export.bat
```

Esto configura PATH, variables de entorno y el entorno Python.

El entorno Python se instala en:
```
%USERPROFILE%\.espressif\python_env\idf5.3_py3.14_env
```

---

## Estructura de un proyecto

```
mi_proyecto/
  CMakeLists.txt            Archivo principal del proyecto
  sdkconfig                 Configuracion actual (no subir a git)
  sdkconfig.defaults        Configuracion por defecto (subir a git)
  partitions.csv            Tabla de particiones (opcional)
  .gitignore                Ignorar build/, sdkconfig, credentials.h
  main/
    CMakeLists.txt           Registro de componentes
    main.c                   Punto de entrada app_main()
    otros_modulos.c/h        Modulos del proyecto
    credentials.h            Credenciales (gitignored)
    credentials.h.template   Template de credenciales (git subido)
  build/                     Build artifacts (ignorado por git)
  docs/                      Documentacion
```

### CMakeLists.txt principal

```cmake
cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(mi_proyecto)
```

### CMakeLists.txt de main/

```cmake
idf_component_register(
    SRCS
        "main.c"
        "modulo1.c"
        "modulo2.c"
    INCLUDE_DIRS
        "."
    REQUIRES
        nvs_flash
        esp_wifi
        esp_event
        esp_netif
        esp_http_client
        esp_timer
        json
        driver
        log
        mbedtls
        lwip
)
```

### separacion de credenciales

**credentials.h** (NO subir a git — agregar a .gitignore):
```c
#pragma once
#define WIFI_SSID    "mi_red"
#define WIFI_PASS    "mi_password"
#define BOT_TOKEN    "123456:ABCdef..."
```

**credentials.h.template** (subir a git):
```c
#pragma once
#define WIFI_SSID    "nombre_de_tu_wifi"
#define WIFI_PASS    "tu_contraseña"
#define BOT_TOKEN    "tu_token_de_telegram"
```

**.gitignore:**
```
build/
main/credentials.h
sdkconfig
sdkconfig.old
.vscode/
.idea/
```

---

## Como flashear el ESP32

### Requisitos previos

1. Tener el ESP-IDF instalado y exportado
2. Tener el ESP32 conectado por USB
3. Saber el puerto COM del dispositivo

### Identificar el puerto COM

En Windows:
```powershell
Get-CimInstance Win32_PnPEntity | Where-Object { $_.Name -match "COM|USB.*SERIAL|CH340|CH343|CP210" }
```

En Linux:
```bash
ls /dev/ttyUSB* /dev/ttyACM*
```

El ESP32-S3 suele aparecer como:
- `COM8` (Windows)
- `/dev/ttyACM0` o `/dev/ttyUSB0` (Linux)

### Compilar

```bash
cd /ruta/del/proyecto
idf.py build
```

Esto genera:
- `build/mi_proyecto.bin` — firmware principal
- `build/bootloader/bootloader.bin` — bootloader
- `build/partition_table/partition-table.bin` — tabla de particiones

### Grabar (flashear)

```bash
idf.py -p COM8 flash
```

Esto escribe en el ESP32:
1. Bootloader en `0x0`
2. Tabla de particiones en `0x8000`
3. Aplicacion en `0x10000`

### Grabar manualmente con esptool.py

```bash
python -m esptool --chip esp32s3 -p COM8 -b 460800 \
  --before default_reset --after hard_reset \
  write_flash --flash_mode dio --flash_size 16MB --flash_freq 80m \
  0x0 build/bootloader/bootloader.bin \
  0x8000 build/partition_table/partition-table.bin \
  0x10000 build/esp32_telegram.bin
```

### Ver salida serial (monitor)

```bash
idf.py -p COM8 monitor
```

Comandos del monitor:
| Tecla | Accion |
|---|---|
| `Ctrl + ]` | Salir del monitor |
| `Ctrl + T` | Menu de comandos |
| `Ctrl + T` + `Ctrl + H` | Ayuda |

El monitor ademas:
- Decodifica panicos (backtrace con nombres de funciones)
- Aplica colores a los logs
- Permite reiniciar (Ctrl+T, Ctrl+R)

### Si el puerto COM da "Acceso denegado"

```powershell
# En Windows, matar procesos Python que bloquean el puerto
taskkill /F /IM python.exe
# Reintentar
idf.py -p COM8 flash
```

Esto pasa cuando se aborta `idf.py monitor` con Ctrl+C y quedan procesos
Python en segundo plano.

### Configuracion de velocidad de flasheo

Por defecto: 460800 baudios.
Si hay errores, bajar a 115200:
```bash
idf.py -p COM8 -b 115200 flash
```

### Modo descarga (download mode)

Si el ESP32 no responde:
1. Mantener presionado BOOT (GPIO0 a GND)
2. Presionar y soltar EN (RST)
3. Soltar BOOT
4. Reintentar flasheo

En ESP32-S3-CAM: el boton BOOT esta etiquetado como "BOOT" o "SW1".

---

## Configuracion del hardware (sdkconfig)

### sdkconfig.defaults vs sdkconfig

| Archivo | Descripcion |
|---|---|
| `sdkconfig` | Configuracion actual (generada por menuconfig, no subir a git) |
| `sdkconfig.defaults` | Valores por defecto (subir a git) |

### Configuracion tipica para ESP32-S3 N16R8

```
CONFIG_IDF_TARGET="esp32s3"
CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ=240
CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y
CONFIG_ESPTOOLPY_FLASHMODE_QIO=y
CONFIG_ESPTOOLPY_FLASHFREQ_80M=y
CONFIG_ESP32S3_SPIRAM_SUPPORT=y
CONFIG_SPIRAM_MODE_OCT=y
CONFIG_SPIRAM_SPEED_80M=y
CONFIG_PARTITION_TABLE_CUSTOM=y
CONFIG_PARTITION_TABLE_CUSTOM_FILENAME="partitions.csv"
CONFIG_ESP_HTTP_CLIENT_ENABLE_HTTPS=y
CONFIG_MBEDTLS_CERTIFICATE_BUNDLE=y
CONFIG_MBEDTLS_DYNAMIC_BUFFER=y
```

### menuconfig

Para cambiar configuracion:
```bash
idf.py menuconfig
```

Opciones importantes:
| Ruta en menuconfig | Descripcion |
|---|---|
| `Component config → ESP-AT → WiFi` | Buffer sizes |
| `Component config → mbedTLS` | Certificados, buffers dinamicos |
| `Component config → HTTP Transport` | Timeouts, keep-alive |
| `Partition Table` | Tabla de particiones |
| `Serial flasher config` | Puerto, velocidad, flash size |

### Tabla de particiones (partitions.csv)

```
# Name,   Type, SubType, Offset,  Size,   Flags
nvs,      data, nvs,     0x9000,  0x6000,
phy_init, data, phy,     0xf000,  0x1000,
factory,  app,  factory, 0x10000, 0x300000,
storage,  data, spiffs,  0x310000,0xCF0000,
```

Para 16MB flash:
- factory (app): 3MB
- storage (spiffs): ~13MB (para datos, web, etc.)

---

## RMT — Lectura de sensores 1-Wire (DHT11)

### Que es RMT

RMT (Remote Control) es un periferico del ESP32 disenado originalmente para
controles remotos IR, pero ideal para protocolos 1-Wire como el DHT11.

**Ventajas sobre bit-bang:**
- Captura pulsos en hardware sin intervencion del CPU
- No se pierde datos por interrupciones o latencia
- Precision de microsegundos
- Funciona en cualquier core

### Arquitectura del RMT

```
RMT RX Channel
  GPIO ---> [Edge Detector] ---> [FIFO de simbolos]
                                       |
                                   [Interrupt / DMA]
                                       |
                                   [Cola de eventos]
                                       |
                                   [Aplicacion]
```

Cada simbolo RMT captura: `[level0, duration0, level1, duration1]`
- Representa un par de pulsos (bajo+alto)
- Duration en ticks (1 tick = 1/resolution segundos)
- Resolucion tipica: 1 MHz (1 tick = 1 us)

### Configuracion del canal RX

```c
#define RMT_RESOLUTION_HZ  1000000    // 1 us por tick
#define RMT_SYMBOL_BUF_SIZE 128       // Simbolos en buffer

rmt_rx_channel_config_t rx_cfg = {
    .gpio_num = DHT_GPIO_NUM,
    .clk_src = RMT_CLK_SRC_DEFAULT,
    .resolution_hz = RMT_RESOLUTION_HZ,
    .mem_block_symbols = RMT_SYMBOL_BUF_SIZE,
    .flags.invert_in = false,
    .flags.with_dma = false,          // DMA opcional
};
rmt_new_rx_channel(&rx_cfg, &chan);
```

### Limite del rango de captura

Para ESP32-S3: `RMT_LL_MAX_IDLE_VALUE = 32767` ticks.

```c
rmt_receive_config_t rx_config = {
    .signal_range_min_ns = 1000,      // Ignorar ruido < 1 us
    .signal_range_max_ns = 32767000,  // MAXIMO para ESP32-S3
};
```

> **IMPORTANTE**: `signal_range_max_ns` no puede exceder `32767000` en ESP32-S3.
> Con 50ms o 40ms da error `ESP_ERR_INVALID_ARG`.

### Flujo de lectura del DHT11

```
1. [RMT] Se arma recepcion con rmt_receive()
2. [ESP32] GPIO como OUTPUT, pull LOW por 25ms (start signal)
3. [ESP32] GPIO HIGH por 40us, luego INPUT con pull-up
4. [DHT11] Responde: 80us LOW + 80us HIGH
5. [DHT11] Envia 40 bits:
   - Bit "0": 50us LOW + 26us HIGH
   - Bit "1": 50us LOW + 70us HIGH
6. [RMT] Genera interrupcion al detectar idle > max_range
7. [ESP32] Decodifica los 40 bits + checksum
```

### Codigo de lectura basico

```c
// Armar recepcion RMT
rmt_receive(chan, rx_buf, sizeof(rx_buf), &rx_config);

// Generar start signal
gpio_set_level(pin, 0);      // LOW
ets_delay_us(25000);          // 25ms
gpio_set_level(pin, 1);      // HIGH
ets_delay_us(40);             // 40us
gpio_set_direction(pin, GPIO_MODE_INPUT);

// Esperar datos (con timeout de 500ms)
xQueueReceive(done_queue, &rx_data, pdMS_TO_TICKS(500));

// Decodificar
size_t num = rx_data.num_symbols;
// Buscar start signal (duration0 > 20000 ticks)
// Saltar 2 simbolos (start signal + respuesta)
// Decodificar 40 bits:
//   d1 > 40 => bit "1"
//   d1 < 40 => bit "0"
// Validar checksum: byte0+byte1+byte2+byte3 == byte4
```

### Formato de datos del DHT11

```
Byte 0: Humedad (entero)
Byte 1: Humedad (decimal) — casi siempre 0
Byte 2: Temperatura (entero)
Byte 3: Temperatura (decimal) — casi siempre 0
Byte 4: Checksum = byte0 + byte1 + byte2 + byte3
```

### Decodificacion de bits

```c
uint8_t raw[5] = {0};
int bit_idx = 0;

for (int i = bit_start; i < num_symbols && bit_idx < 40; i++) {
    uint16_t d0 = rx_buf[i].duration0;  // LOW pulse
    uint16_t d1 = rx_buf[i].duration1;  // HIGH pulse

    if (d0 >= 20 && d0 <= 80 && d1 >= 10 && d1 <= 120) {
        raw[bit_idx / 8] <<= 1;
        if (d1 > 40) raw[bit_idx / 8] |= 1;  // Bit "1"
        bit_idx++;
    }
}

// Validar checksum
if (raw[0] + raw[1] + raw[2] + raw[3] == raw[4]) {
    temperatura = (float)raw[2];
    humedad = (float)raw[0];
}
```

### Deteccion de respuesta del DHT11

El metodo mas confiable: **no buscar la respuesta con umbrales**, sino saltar
directamente los primeros 2 simbolos despues del start signal:

```c
// Encontrar start signal (bajo por >20ms)
int start_idx = -1;
for (int i = 0; i < num_symbols; i++) {
    if (rx_buf[i].duration0 > 20000) {
        start_idx = i;
        break;
    }
}
// Saltar start signal y respuesta
int bit_start = start_idx + 2;
```

Esto evita problemas con la respuesta del DHT11 que a veces aparece con
pulsos mas cortos de lo esperado.

---

## GPIO — Pines, pull-ups y buenas practicas

### Configuracion basica

```c
gpio_config_t io_conf = {
    .pin_bit_mask = (1ULL << GPIO_NUM),
    .mode = GPIO_MODE_OUTPUT,          // o GPIO_MODE_INPUT
    .pull_up_en = GPIO_PULLUP_ENABLE,  // Pull-up interno (~45k)
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_DISABLE,
};
gpio_config(&io_conf);
```

### Cambio entre OUTPUT e INPUT

```c
// De OUTPUT a INPUT
conf.mode = GPIO_MODE_INPUT;
gpio_config(&conf);

// De INPUT a OUTPUT
conf.mode = GPIO_MODE_OUTPUT;
gpio_config(&conf);
```

### Pull-up interno vs externo

| Tipo | Resistencia | Confiable? |
|---|---|---|
| Pull-up interno ESP32 | ~45k ohms | Para DHT11: Borde |
| Pull-up externo | 4.7k ohms | Recomendado para DHT11 |
| Sin pull-up | — | Flotante, lecturas erraticas |

**Para DHT11:** el pull-up interno de ~45k puede no ser suficiente.
Agregar una resistencia externa de 4.7k entre DATA y 3.3V garantiza
flancos de subida limpios.

### RMT y GPIO matrix

Cuando se usa RMT, el GPIO se configura mediante la matriz de senales
(GPIO matrix), no el IOMUX. Esto significa que:

- `gpio_set_direction()` NO afecta al RMT
- RMT sigue funcionando aunque se cambie el GPIO brevemente a OUTPUT
- Es seguro cambiar el GPIO a OUTPUT para el start signal y luego a INPUT

---

## WiFi — Conexion y reconexion automatica

### Inicializacion

```c
esp_netif_init();
esp_event_loop_create_default();
esp_netif_create_default_wifi_sta();

wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
esp_wifi_init(&cfg);

// Registrar event handlers
esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, handler, NULL);
esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, handler, NULL);
```

### Conexion

```c
wifi_config_t wifi_config = {
    .sta = {
        .ssid = "MI_RED",
        .password = "MI_PASSWORD",
        .threshold.authmode = WIFI_AUTH_WPA_PSK,
    },
};
esp_wifi_set_mode(WIFI_MODE_STA);
esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
esp_wifi_start();
```

### Event handler

```c
static void handler(void *arg, esp_event_base_t base, int32_t id, void *data) {
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        // Reintentar con contador
        if (retry_count < MAX_RETRY) {
            esp_wifi_connect();
            retry_count++;
        }
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)data;
        ESP_LOGI(TAG, "IP: " IPSTR, IP2STR(&event->ip_info.ip));
        retry_count = 0;
        s_is_connected = true;
    }
}
```

### Red de respaldo (fallback)

Estrategia: probar red primaria, si falla probar secundaria.

```c
if (try_connect(WIFI_SSID_PRIMARY, WIFI_PASS_PRIMARY) != ESP_OK) {
    ESP_LOGW(TAG, "Fallback a red secundaria...");
    try_connect(WIFI_SSID_SECONDARY, WIFI_PASS_SECONDARY);
}
```

### Reconexion en loop

```c
void reconnect_loop(void *arg) {
    while (1) {
        if (!s_is_connected) {
            try_connect(WIFI_SSID_PRIMARY, WIFI_PASS_PRIMARY);
        }
        vTaskDelay(pdMS_TO_TICKS(30000));
    }
}
```

### Obtener informacion de la conexion

```c
bool wifi_manager_is_connected(void);
esp_netif_ip_info_t wifi_manager_get_ip_info(void);
int8_t wifi_manager_get_rssi(void);     // dBm (mejor si > -60)
const char *wifi_manager_get_ssid(void);
```

---

## HTTPS — Cliente HTTP con certificados

### Configuracion basica

```c
esp_http_client_config_t config = {
    .url = "https://api.open-meteo.com/v1/forecast",
    .timeout_ms = 10000,
    .crt_bundle_attach = esp_crt_bundle_attach,  // Certificados incluidos
};
esp_http_client_handle_t client = esp_http_client_init(&config);
```

### Certificados SSL (certificate bundle)

El ESP-IDF incluye un bundle de certificados CA que se activa con:

```
CONFIG_MBEDTLS_CERTIFICATE_BUNDLE=y
CONFIG_MBEDTLS_CERTIFICATE_BUNDLE_DEFAULT_SYSTEM_CA_CERTS=y
```

Esto permite HTTPS sin necesidad de certificados individuales.
El bundle se genera en `build/x509_crt_bundle.S` y se linkea al firmware.

### GET request

```c
esp_err_t http_get(const char *url, char *buffer, int buffer_size) {
    esp_http_client_config_t config = {
        .url = url,
        .timeout_ms = 10000,
        .crt_bundle_attach = esp_crt_bundle_attach,
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);

    esp_err_t err = esp_http_client_open(client, 0);  // 0 = GET
    esp_http_client_fetch_headers(client);
    int status = esp_http_client_get_status_code(client);

    int total = 0;
    while (total < buffer_size - 1) {
        int read = esp_http_client_read(client, buffer + total,
                                        buffer_size - 1 - total);
        if (read <= 0) break;
        total += read;
    }
    buffer[total] = '\0';

    esp_http_client_close(client);
    esp_http_client_cleanup(client);
    return (status == 200) ? ESP_OK : ESP_FAIL;
}
```

### POST request (para Telegram)

```c
esp_http_client_set_method(client, HTTP_METHOD_POST);
esp_http_client_set_header(client, "Content-Type", "application/json");
esp_http_client_open(client, strlen(post_data));
esp_http_client_write(client, post_data, strlen(post_data));
// ... leer respuesta
```

### Tiempos de espera (timeouts)

| Operacion | Timeout recomendado |
|---|---|
| Conexion inicial | 10s |
| Lectura de datos | 15s (Telegram polling) |
| Respuesta completa | 15-30s |

```c
.timeout_ms = 15000,  // Tiempo total de la operacion
```

---

## cJSON — Parseo de JSON

### Incluir en proyecto

En `main/CMakeLists.txt`:
```cmake
REQUIRES json
```

### Parsear respuesta

```c
#include "cJSON.h"

char *respuesta = obtener_respuesta_http();
cJSON *root = cJSON_Parse(respuesta);
if (!root) {
    ESP_LOGE(TAG, "Error parseando JSON");
    return ESP_FAIL;
}

// Acceder a objetos
cJSON *current = cJSON_GetObjectItem(root, "current");
cJSON *temp = cJSON_GetObjectItem(current, "temperature_2m");
float temperatura = (float)temp->valuedouble;

// Acceder a arrays
cJSON *array = cJSON_GetObjectItem(root, "results");
int n = cJSON_GetArraySize(array);
for (int i = 0; i < n; i++) {
    cJSON *item = cJSON_GetArrayItem(array, i);
    // ...
}

cJSON_Delete(root);  // Liberar memoria!
```

### Construir JSON

```c
cJSON *json = cJSON_CreateObject();
cJSON_AddStringToObject(json, "chat_id", "123456");
cJSON_AddStringToObject(json, "text", "Hola mundo");

// Anidar objetos
cJSON *keyboard = cJSON_CreateObject();
cJSON_AddItemToObject(json, "reply_markup", keyboard);

// Arrays
cJSON *rows = cJSON_CreateArray();
cJSON_AddItemToObject(keyboard, "inline_keyboard", rows);

char *payload = cJSON_PrintUnformatted(json);
// Enviar payload...
free(payload);
cJSON_Delete(json);
```

---

## Bot de Telegram — Polling y teclado inline

### Como funciona

```
ESP32                          Telegram API
  |                                  |
  |-- POST /getUpdates?offset=X ---->|  Polling de mensajes
  |<-- {"ok":true,"result":[...]} ---|
  |                                  |
  |-- POST /sendMessage ------------>|  Enviar respuesta
  |<-- {"ok":true} ------------------|
  |                                  |
```

### Token del bot

Crear bot con [@BotFather](https://t.me/BotFather) en Telegram.
El token tiene formato: `1234567890:ABCdefGHIjklmNOPqrstUVWxyz`.

### Polling de updates

```c
char url[256];
snprintf(url, sizeof(url),
    "%s/getUpdates?offset=%lld&timeout=2&limit=1",
    TG_API_BASE, last_update_id + 1);

// timeout=2: polling largo (long polling), 2 segundos de espera
// limit=1: un mensaje por request
// offset: confirmar mensajes recibidos
```

### Deteccion de chat_id

El chat_id se descubre al recibir el primer mensaje. No es necesario
configurarlo manualmente.

```c
if (strcmp(text, "/start") == 0) {
    // Guardar chat_id al recibir /start
    snprintf(chat_id, sizeof(chat_id), "%lld", message.chat.id);
    s_chat_id_known = true;
    enviar_menu();
}
```

### Teclado inline

```c
cJSON *keyboard = cJSON_CreateObject();
cJSON *rows = cJSON_CreateArray();

// Fila 1
cJSON *row1 = cJSON_CreateArray();
cJSON_AddItemToArray(row1, crear_boton("Datos", "callback_datos"));
cJSON_AddItemToArray(rows, row1);

cJSON_AddItemToObject(keyboard, "inline_keyboard", rows);
cJSON_AddItemToObject(json, "reply_markup", keyboard);
```

Funcion auxiliar para crear botones:
```c
cJSON *crear_boton(const char *texto, const char *callback_data) {
    cJSON *btn = cJSON_CreateObject();
    cJSON_AddStringToObject(btn, "text", texto);
    cJSON_AddStringToObject(btn, "callback_data", callback_data);
    return btn;
}
```

### Procesar callback queries

```c
cJSON *callback = cJSON_GetObjectItem(update, "callback_query");
if (callback) {
    cJSON *data = cJSON_GetObjectItem(callback, "data");
    cJSON *id = cJSON_GetObjectItem(callback, "id");
    procesar_comando(data->valuestring);

    // Responder callback (quita el reloj del boton)
    char url[512];
    snprintf(url, sizeof(url),
        "%s/answerCallbackQuery?callback_query_id=%s&text=OK",
        TG_API_BASE, id->valuestring);
    http_get(url, buf, sizeof(buf));
}
```

---

## FreeRTOS — Tareas y arquitectura multinucleo

### Creacion de tareas

```c
xTaskCreatePinnedToCore(
    funcion,          // Funcion de la tarea
    "nombre",         // Nombre para debug
    stack_size,       // Tamano del stack en bytes
    NULL,             // Parametro
    prioridad,        // Prioridad (mayor = mas prioridad)
    NULL,             // Handle
    core_id);         // Nucleo: 0 o 1
```

### Distribucion tipica en ESP32-S3 (dual-core)

| Tarea | Core | Stack | Prioridad | Periodo |
|---|---|---|---|---|
| sensor_task | 1 | 8192 | 5 | 30s |
| telegram_task | 0 | 12288 | 5 | 3s |
| wifi_reconnect | 1 | 4096 | 3 | 30s |

- **Core 0** (PRO CPU): tareas de red, protocolos
- **Core 1** (APP CPU): tareas de sensor, control
- Tareas de WiFi y TCP/IP corren en core 0 por defecto

### Prioridades

| Prioridad | Uso tipico |
|---|---|
| 1-3 | Tareas de bajo perfil (reconexion, background) |
| 4-6 | Tareas de operacion normal (sensor, telegram) |
| 7-10 | Tareas de tiempo real critico (audio, motores) |
| 23 | Tarea interna del driver WiFi |
| 24 | Tarea interna del driver WiFi |

### Colas para comunicacion entre tareas

```c
// Crear cola
QueueHandle_t queue = xQueueCreate(1, sizeof(dato_t));

// Enviar desde interrupcion
xQueueSendFromISR(queue, &data, &higher_prio_woken);

// Recibir desde tarea
xQueueReceive(queue, &data, pdMS_TO_TICKS(500));
```

### vTaskDelay

```c
vTaskDelay(pdMS_TO_TICKS(1000));  // Esperar 1 segundo
```

NO usar `vTaskDelay(1000 / portTICK_PERIOD_MS)` — usar `pdMS_TO_TICKS()`.

### app_main()

```c
void app_main(void) {
    // 1. Inicializar NVS
    ESP_ERROR_CHECK(nvs_flash_init());

    // 2. Inicializar modulos
    ESP_ERROR_CHECK(wifi_manager_init());
    ESP_ERROR_CHECK(dht_reader_init());
    ESP_ERROR_CHECK(led_control_init());
    ESP_ERROR_CHECK(telegram_bot_init());

    // 3. Conectar WiFi y NTP
    wifi_manager_connect();
    sntp_setoperatingmode(SNTP_OPMODE_POLL);
    sntp_setservername(0, "pool.ntp.org");
    sntp_init();

    // 4. Crear tareas
    xTaskCreatePinnedToCore(sensor_task, "sensor", 8192, NULL, 5, NULL, 1);
    xTaskCreatePinnedToCore(telegram_task, "telegram", 12288, NULL, 5, NULL, 0);
    xTaskCreatePinnedToCore(reconnect_loop, "wifi_reconnect", 4096, NULL, 3, NULL, 1);
}
```

> `app_main()` retorna inmediatamente. No poner loops infinitos ahi.

---

## NTP — Sincronizacion de hora

### Configuracion

```c
#include "lwip/apps/sntp.h"

sntp_setoperatingmode(SNTP_OPMODE_POLL);
sntp_setservername(0, "pool.ntp.org");  // Servidor NTP
sntp_init();
```

### Esperar sincronizacion

```c
time_t now;
struct tm ti;

time(&now);
localtime_r(&now, &ti);

// Verificar si el ano es valido (NTP sincronizado)
if (ti.tm_year > (2026 - 1900)) {  // Ano > 2026
    ESP_LOGI(TAG, "Hora sincronizada: %d-%02d-%02d %02d:%02d",
             ti.tm_year + 1900, ti.tm_mon + 1,
             ti.tm_mday, ti.tm_hour, ti.tm_min);
}
```

### Reportes programados

```c
static bool is_report_hour(int hour) {
    return (hour == 7 || hour == 13 || hour == 20);
}

// En el loop de sensor_task:
if (s_time_synced) {
    struct tm ti;
    time_t now; time(&now); localtime_r(&now, &ti);
    if (is_report_hour(ti.tm_hour) && ti.tm_hour != last_report_hour) {
        last_report_hour = ti.tm_hour;
        enviar_reporte_completo();
    }
}
```

---

## PSRAM — Memoria externa

### Configuracion

Para ESP32-S3 N16R8 (16MB flash + 8MB PSRAM octal):

```
CONFIG_ESP32S3_SPIRAM_SUPPORT=y
CONFIG_SPIRAM=y
CONFIG_SPIRAM_MODE_OCT=y
CONFIG_SPIRAM_SPEED_80M=y
```

### Uso

El PSRAM se agrega automaticamente al heap allocator:
```
I (910) esp_psram: Adding pool of 8192K of PSRAM memory to heap allocator
```

### Reserva de RAM interna para DMA

```c
esp_psram: Reserving pool of 32K of internal memory for DMA/internal allocations
```

Esto garantiza que haya RAM interna disponible para operaciones DMA.

### Cuando usar PSRAM vs RAM interna

| Tipo | Ventaja | Uso tipico |
|---|---|---|
| RAM interna (SRAM) | Rapida, DMA | Buffers de red, stack de tareas, DMA |
| PSRAM | Mucha capacidad | Datos grandes: JSON, respuestas HTTP, buffers |

---

## Errores comunes y soluciones

### "signal_range_max_ns too big" en RMT

**Causa:** `RMT_LL_MAX_IDLE_VALUE = 32767` para ESP32-S3.
Con resolucion de 1 MHz, el maximo es 32767000 ns (32.767 ms).

**Solucion:** usar exactamente `32767000`:
```c
.signal_range_min_ns = 1000,
.signal_range_max_ns = 32767000,
```

### Puerto COM bloqueado

```
Could not open port COM8: PermissionError(13, 'Acceso denegado')
```

**Causa:** Procesos Python en segundo plano del monitor anterior.

**Solucion:**
```powershell
taskkill /F /IM python.exe
idf.py -p COM8 flash
```

### DHT11 no responde o lecturas erraticas

**Sintomas:**
- "Only X bits decoded" (X < 40)
- Checksum mismatch
- Valores de temperatura fijos o 0

**Causas y soluciones:**
1. Pull-up debil → agregar resistencia externa de 4.7k entre DATA y 3.3V
2. Alimentacion desde pin 3.3V del ESP32 → usar 3.3V externo
3. Rango RMT muy justo → usar 32767000 ns
4. Mala deteccion de respuesta → saltar 2 simbolos tras start signal

### El monitor no muestra colores

```bash
idf.py -p COM8 monitor --force-color
```

### "Brownout detector" se dispara

Si el LED de la placa parpadea y el ESP32 se reinicia:
- Usar una fuente de alimentacion mas potente (>500mA)
- Agregar capacitor de 100-470 uF entre 3.3V y GND
- Deshabilitar brownout: `CONFIG_ESP_BROWNOUT_DET=y` → n

### "A stack overflow in task x" detectado

Aumentar el stack size de la tarea en `xTaskCreatePinnedToCore()`.
Valores tipicos:
- sensor_task: 4096-8192
- telegram_task: 8192-16384 (JSON parsing requiere mas)
- wifi_reconnect: 2048-4096

---

## Pines seguros en ESP32-S3-CAM

### Pines disponibles para uso general

| Pin | Notas |
|---|---|
| GPIO14 | Ideal para sensores (DHT11) |
| GPIO21 | General purpose |
| GPIO47 | General purpose |
| GPIO1 | ADC/Touch (si no se usa analogico) |
| GPIO2 | ADC/Touch + LED integrado |

### Pines de la camara (NO usar para sensores)

GPIO4-7, GPIO8-13, GPIO15-18 — usados por la camara en la placa.

### Strapping pins (NO usar)

GPIO0, GPIO3, GPIO45, GPIO46 — determinan el modo de boot.
Si se usan, el ESP32 puede no arrancar.

### Otros pines reservados

| Pines | Reservado para |
|---|---|
| 35-37 | PSRAM |
| 19-20 | USB |
| 38-42 | SD Card / JTAG |
| 43-44 | Serial (UART) |
| 48 | WS2812 LED (placa CAM) |

---

## Ejemplos minimos

En `ejemplos/` hay archivos .c auto-contenidos que puedes copiar a un proyecto
ESP-IDF para probar conceptos individuales:

| Archivo | Descripcion |
|---|---|
| `dht11_rmt.c` | Lectura de DHT11 con RMT, callback en ISR, cola de eventos |
| `wifi_connect.c` | Conexion WiFi con reconexion automatica y event group |
| `telegram_bot.c` | Bot de Telegram con polling, deteccion de chat_id, comandos |
| `https_client.c` | Cliente HTTPS con esp_http_client + cJSON para Open-Meteo |

Cada archivo incluye en un comentario los REQUIRES necesarios en CMakeLists.txt
y las opciones de sdkconfig requeridas (por ejemplo, `CONFIG_MBEDTLS_CERTIFICATE_BUNDLE=y`).

Para usar:
```bash
cp ejemplos/dht11_rmt.c tu_proyecto/main/
# Agregar los REQUIRES indicados en el comentario a main/CMakeLists.txt
# Ejecutar idf.py menuconfig si se requieren opciones adicionales
idf.py build flash monitor
```

## Flujo de desarrollo recomendado

```
1. Escribir codigo
2. idf.py build          ← Compilar
3. Si hay errores:       ← Corregir y volver a 2
4. idf.py -p COM8 flash  ← Grabar
5. idf.py -p COM8 monitor ← Ver resultados
6. Si falla:             ← Debuggear y volver a 1
7. git add + git commit  ← Versionar
```

### Ciclo rapido de prueba

Para cambios pequenos:
```powershell
idf.py build && idf.py -p COM8 flash && idf.py -p COM8 monitor
```

---

## Referencias

- [ESP-IDF Programming Guide](https://docs.espressif.com/projects/esp-idf/en/latest/)
- [ESP32-S3 Technical Reference Manual](https://www.espressif.com/sites/default/files/documentation/esp32-s3_technical_reference_manual_en.pdf)
- [RMT Driver Docs](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-reference/peripherals/rmt.html)
- [cJSON Documentation](https://github.com/DaveGamble/cJSON)
- [Telegram Bot API](https://core.telegram.org/bots/api)
- [Open-Meteo API](https://open-meteo.com/)
