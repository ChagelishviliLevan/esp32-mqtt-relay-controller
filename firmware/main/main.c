#include <string.h>

#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "mqtt_client.h"
#include "nvs_flash.h"
#include "sdkconfig.h"

// GPIO assignments for the earlier two-output bench wiring.
#define RELAY1_PIN GPIO_NUM_21
#define RELAY2_PIN GPIO_NUM_19
#define RELAY_ON 0
#define RELAY_OFF 1

static const char *TAG = "bench_relay";

#ifdef CONFIG_RELAY_NETWORK_CONTROL

static esp_mqtt_client_handle_t mqtt_client;

static void handle_command(esp_mqtt_event_handle_t message)
{
    const size_t topic_length = strlen(CONFIG_RELAY_MQTT_TOPIC);
    if (message->retain || message->current_data_offset != 0 || message->total_data_len != 1 ||
        message->data_len != 1 || !message->data || !message->topic ||
        message->topic_len < 0 || (size_t)message->topic_len != topic_length ||
        memcmp(message->topic, CONFIG_RELAY_MQTT_TOPIC, topic_length) != 0) {
        return;
    }

    switch (message->data[0]) {
    case '1':
        gpio_set_level(RELAY1_PIN, RELAY_ON);
        break;
    case '2':
        gpio_set_level(RELAY1_PIN, RELAY_OFF);
        break;
    case '3':
        gpio_set_level(RELAY2_PIN, RELAY_ON);
        break;
    case '4':
        gpio_set_level(RELAY2_PIN, RELAY_OFF);
        break;
    default:
        break;
    }
}

static void mqtt_event_handler(void *arg, esp_event_base_t base, int32_t id, void *event_data)
{
    (void)arg;
    (void)base;
    esp_mqtt_event_handle_t event = event_data;

    switch (id) {
    case MQTT_EVENT_CONNECTED:
        if (esp_mqtt_client_subscribe(event->client, CONFIG_RELAY_MQTT_TOPIC, 0) < 0) {
            ESP_LOGE(TAG, "Could not subscribe to the command topic");
        }
        break;
    case MQTT_EVENT_DATA:
        handle_command(event);
        break;
    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGW(TAG, "MQTT disconnected");
        break;
    default:
        break;
    }
}

static void start_mqtt(void)
{
    if (mqtt_client) {
        return;
    }

    const esp_mqtt_client_config_t mqtt_config = {
        .broker.address.uri = CONFIG_RELAY_MQTT_URI,
        .credentials.username = CONFIG_RELAY_MQTT_USERNAME,
        .credentials.authentication.password = CONFIG_RELAY_MQTT_PASSWORD,
    };
    mqtt_client = esp_mqtt_client_init(&mqtt_config);
    if (!mqtt_client) {
        ESP_LOGE(TAG, "Could not initialize the MQTT client");
        return;
    }

    esp_err_t result = esp_mqtt_client_register_event(mqtt_client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    if (result == ESP_OK) {
        result = esp_mqtt_client_start(mqtt_client);
    }
    if (result != ESP_OK) {
        ESP_LOGE(TAG, "Could not start MQTT: %s", esp_err_to_name(result));
        esp_mqtt_client_destroy(mqtt_client);
        mqtt_client = NULL;
    }
}

static void wifi_event_handler(void *arg, esp_event_base_t base, int32_t id, void *event_data)
{
    (void)arg;
    (void)event_data;

    if (base == WIFI_EVENT && (id == WIFI_EVENT_STA_START || id == WIFI_EVENT_STA_DISCONNECTED)) {
        esp_err_t result = esp_wifi_connect();
        if (result != ESP_OK) {
            ESP_LOGW(TAG, "Wi-Fi connection attempt failed: %s", esp_err_to_name(result));
        }
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        start_mqtt();
    }
}

static void start_network_control(void)
{
    wifi_config_t wifi_config = {
        .sta.threshold.authmode = WIFI_AUTH_WPA2_PSK,
    };
    const size_t ssid_length = strlen(CONFIG_RELAY_WIFI_SSID);
    const size_t wifi_password_length = strlen(CONFIG_RELAY_WIFI_PASSWORD);
    const char *topic = CONFIG_RELAY_MQTT_TOPIC;
    const char *uri = CONFIG_RELAY_MQTT_URI;
    if (ssid_length == 0 || ssid_length > sizeof(wifi_config.sta.ssid) ||
        wifi_password_length < 8 || wifi_password_length >= sizeof(wifi_config.sta.password) ||
        strncmp(uri, "mqtt://", sizeof("mqtt://") - 1) != 0 || strlen(uri) <= sizeof("mqtt://") - 1 ||
        !CONFIG_RELAY_MQTT_USERNAME[0] || !CONFIG_RELAY_MQTT_PASSWORD[0] ||
        !topic[0] || strpbrk(topic, "+#")) {
        ESP_LOGW(TAG, "Network control needs complete bench Wi-Fi and MQTT settings");
        return;
    }

    memcpy(wifi_config.sta.ssid, CONFIG_RELAY_WIFI_SSID, ssid_length);
    memcpy(wifi_config.sta.password, CONFIG_RELAY_WIFI_PASSWORD, wifi_password_length);

    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    ESP_ERROR_CHECK(esp_netif_create_default_wifi_sta() ? ESP_OK : ESP_FAIL);

    wifi_init_config_t config = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&config));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
}

#endif

void app_main(void)
{
    ESP_ERROR_CHECK(gpio_reset_pin(RELAY1_PIN));
    ESP_ERROR_CHECK(gpio_reset_pin(RELAY2_PIN));
    ESP_ERROR_CHECK(gpio_set_level(RELAY1_PIN, RELAY_OFF));
    ESP_ERROR_CHECK(gpio_set_level(RELAY2_PIN, RELAY_OFF));
    ESP_ERROR_CHECK(gpio_set_direction(RELAY1_PIN, GPIO_MODE_OUTPUT));
    ESP_ERROR_CHECK(gpio_set_direction(RELAY2_PIN, GPIO_MODE_OUTPUT));

#ifdef CONFIG_RELAY_NETWORK_CONTROL
    start_network_control();
#else
    ESP_LOGI(TAG, "Network control is disabled");
#endif
}
