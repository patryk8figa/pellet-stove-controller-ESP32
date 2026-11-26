#include "WebPanel.hpp"
#include "esp_event.h"
#include "esp_wifi.h"
#include "esp_system.h"
#include "cJSON.h"
#include "Wifipass.h"

extern const uint8_t index_html_start[] asm("_binary_index_html_start");
extern const uint8_t index_html_end[]   asm("_binary_index_html_end");

WebPanel::WebPanel() {
    mutex_ = xSemaphoreCreateMutex();
}

WebPanel::~WebPanel() {
    if (mutex_) {
        vSemaphoreDelete(mutex_);
    }
}

void WebPanel::setWifiMode(bool mode) {
    wifiMode_ = mode;
}

void WebPanel::updateTelemetry(const SystemTelemetry& data) {
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(50)) == pdTRUE) {
        telemetry_ = data;
        xSemaphoreGive(mutex_);
    }
}

SystemSettings WebPanel::getSettings() {
    SystemSettings copy;
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(50)) == pdTRUE) {
        copy = settings_;
        xSemaphoreGive(mutex_);
    }
    return copy;
}

void WebPanel::setSettings(const SystemSettings& newSettings) {
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(50)) == pdTRUE) {
        settings_ = newSettings;
        xSemaphoreGive(mutex_);
    }
}

void WebPanel::wifi_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
    WebPanel* panel = static_cast<WebPanel*>(arg);

    if (event_base == WIFI_EVENT) {
        if (event_id == WIFI_EVENT_STA_START) {
            esp_wifi_connect();
        } else if (event_id == WIFI_EVENT_STA_DISCONNECTED) {
            ESP_LOGW(TAG, "Utracono polaczenie WiFi. Ponowne laczenie...");
            esp_wifi_connect();
        } else if (event_id == WIFI_EVENT_AP_START) {
            ESP_LOGI(TAG, "Tryb AP uruchomiony (192.168.0.22)");
            panel->start_webserver();
        } else if (event_id == WIFI_EVENT_AP_STACONNECTED) {
            ESP_LOGI(TAG, "Klient polaczyl sie z AP");
        }
    } else if (event_base == IP_EVENT) {
        if (event_id == IP_EVENT_STA_GOT_IP) {
            ip_event_got_ip_t* event = static_cast<ip_event_got_ip_t*>(event_data);
            ESP_LOGI(TAG, "Polaczono z WiFi! IP: " IPSTR, IP2STR(&event->ip_info.ip));
            panel->start_webserver();
        }
    }
}

bool WebPanel::init() {
    if (esp_netif_init() != ESP_OK) return false;
    if (esp_event_loop_create_default() != ESP_OK) return false;

    if (wifiMode_ == WiFi_STA) {
        esp_netif_create_default_wifi_sta();
    } else {
        esp_netif_t* ap_netif = esp_netif_create_default_wifi_ap();
        esp_netif_dhcps_stop(ap_netif);

        esp_netif_ip_info_t ip_info = {};
        esp_netif_set_ip4_addr(&ip_info.ip, 192, 168, 0, 22);
        esp_netif_set_ip4_addr(&ip_info.gw, 192, 168, 0, 22);
        esp_netif_set_ip4_addr(&ip_info.netmask, 255, 255, 255, 0);
        esp_netif_set_ip_info(ap_netif, &ip_info);

        esp_netif_dhcps_start(ap_netif);
    }

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, this, nullptr));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, this, nullptr));

    if (wifiMode_ == WiFi_STA) {
        wifi_config_t wifi_config = {};
        std::strncpy(reinterpret_cast<char*>(wifi_config.sta.ssid), WIFI_SSID, sizeof(wifi_config.sta.ssid) - 1);
        std::strncpy(reinterpret_cast<char*>(wifi_config.sta.password), WIFI_PASS, sizeof(wifi_config.sta.password) - 1);

        ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
        ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    } else {
        wifi_config_t wifi_config_ap = {};
        std::strncpy(reinterpret_cast<char*>(wifi_config_ap.ap.ssid), "KociolOS", sizeof(wifi_config_ap.ap.ssid) - 1);
        std::strncpy(reinterpret_cast<char*>(wifi_config_ap.ap.password), "admin1234", sizeof(wifi_config_ap.ap.password) - 1);
        wifi_config_ap.ap.ssid_len = 8;
        wifi_config_ap.ap.channel = 1;
        wifi_config_ap.ap.authmode = WIFI_AUTH_WPA2_PSK;
        wifi_config_ap.ap.max_connection = 4;

        ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
        ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi_config_ap));
    }

    ESP_ERROR_CHECK(esp_wifi_start());
    return true;
}

esp_err_t WebPanel::get_index_handler(httpd_req_t *req) {
    const size_t index_html_size = (index_html_end - index_html_start);
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_send(req, reinterpret_cast<const char*>(index_html_start), index_html_size);
    return ESP_OK;
}

esp_err_t WebPanel::api_status_handler(httpd_req_t *req) {
    WebPanel* self = static_cast<WebPanel*>(req->user_ctx);

    SystemTelemetry tel;
    SystemSettings set;
    if (xSemaphoreTake(self->mutex_, pdMS_TO_TICKS(50)) == pdTRUE) {
        tel = self->telemetry_;
        set = self->settings_;
        xSemaphoreGive(self->mutex_);
    }

    cJSON *root = cJSON_CreateObject();

    // Czujniki podstawowe
    if (tel.temp_furnace > -100.0f) cJSON_AddNumberToObject(root, "temp_furnace", tel.temp_furnace);
    else cJSON_AddNullToObject(root, "temp_furnace");

    if (tel.temp_boiler > -100.0f) cJSON_AddNumberToObject(root, "temp_boiler", tel.temp_boiler);
    else cJSON_AddNullToObject(root, "temp_boiler");

    // Czujniki przygotowane pod rozbudowę
    if (tel.temp_indoor > -100.0f) cJSON_AddNumberToObject(root, "temp_indoor", tel.temp_indoor);
    else cJSON_AddNullToObject(root, "temp_indoor");

    if (tel.humidity_indoor >= 0.0f) cJSON_AddNumberToObject(root, "humidity_indoor", tel.humidity_indoor);
    else cJSON_AddNullToObject(root, "humidity_indoor");

    if (tel.temp_outdoor > -100.0f) cJSON_AddNumberToObject(root, "temp_outdoor", tel.temp_outdoor);
    else cJSON_AddNullToObject(root, "temp_outdoor");

    // Stany wyjść
    cJSON_AddBoolToObject(root, "pump_boiler_on", tel.pump_boiler_on);
    cJSON_AddBoolToObject(root, "pump_co_on", tel.pump_co_on);
    cJSON_AddBoolToObject(root, "burner_on", tel.burner_on);
    cJSON_AddBoolToObject(root, "stm32_connected", tel.stm32_connected);

    // Aktualne nastawy (do synchronizacji UI przy starcie strony)
    cJSON *s = cJSON_AddObjectToObject(root, "settings");
    cJSON_AddNumberToObject(s, "boiler_target", set.boiler_target);
    cJSON_AddNumberToObject(s, "furnace_min", set.furnace_min);
    cJSON_AddNumberToObject(s, "hysteresis", set.hysteresis);
    cJSON_AddNumberToObject(s, "overheat_temp", set.overheat_temp);
    cJSON_AddBoolToObject(s, "overheat_protect", set.overheat_protect);
    cJSON_AddNumberToObject(s, "pump_mode", set.pump_mode);
    cJSON_AddBoolToObject(s, "sched_enabled", set.sched_enabled);
    cJSON_AddStringToObject(s, "sched_start", set.sched_start);
    cJSON_AddStringToObject(s, "sched_end", set.sched_end);

    char *json_string = cJSON_PrintUnformatted(root);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, json_string, std::strlen(json_string));

    cJSON_free(json_string);
    cJSON_Delete(root);
    return ESP_OK;
}

esp_err_t WebPanel::api_settings_handler(httpd_req_t *req) {
    WebPanel* self = static_cast<WebPanel*>(req->user_ctx);
    char buf[512];
    int total_len = req->content_len;

    if (total_len <= 0 || total_len >= static_cast<int>(sizeof(buf))) {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Nieprawidlowy rozmiar danych");
        return ESP_FAIL;
    }

    int received = httpd_req_recv(req, buf, total_len);
    if (received <= 0) {
        return ESP_FAIL;
    }
    buf[received] = '\0';

    ESP_LOGI(TAG, "Odebrano ustawienia JSON: %s", buf);

    cJSON *root = cJSON_Parse(buf);
    if (root == nullptr) {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Bledny JSON");
        return ESP_FAIL;
    }

    if (xSemaphoreTake(self->mutex_, pdMS_TO_TICKS(50)) == pdTRUE) {
        cJSON *item = nullptr;

        if (cJSON_IsNumber(item = cJSON_GetObjectItemCaseSensitive(root, "boiler_target")))
            self->settings_.boiler_target = item->valueint;

        if (cJSON_IsNumber(item = cJSON_GetObjectItemCaseSensitive(root, "furnace_min")))
            self->settings_.furnace_min = item->valueint;

        if (cJSON_IsNumber(item = cJSON_GetObjectItemCaseSensitive(root, "hysteresis")))
            self->settings_.hysteresis = item->valueint;

        if (cJSON_IsNumber(item = cJSON_GetObjectItemCaseSensitive(root, "overheat_temp")))
            self->settings_.overheat_temp = item->valueint;

        if (cJSON_IsBool(item = cJSON_GetObjectItemCaseSensitive(root, "overheat_protect")))
            self->settings_.overheat_protect = cJSON_IsTrue(item);

        if (cJSON_IsNumber(item = cJSON_GetObjectItemCaseSensitive(root, "pump_mode")))
            self->settings_.pump_mode = item->valueint;

        if (cJSON_IsBool(item = cJSON_GetObjectItemCaseSensitive(root, "sched_enabled")))
            self->settings_.sched_enabled = cJSON_IsTrue(item);

        if (cJSON_IsString(item = cJSON_GetObjectItemCaseSensitive(root, "sched_start")) && item->valuestring) {
            std::strncpy(self->settings_.sched_start, item->valuestring, sizeof(self->settings_.sched_start) - 1);
            self->settings_.sched_start[5] = '\0';
        }

        if (cJSON_IsString(item = cJSON_GetObjectItemCaseSensitive(root, "sched_end")) && item->valuestring) {
            std::strncpy(self->settings_.sched_end, item->valuestring, sizeof(self->settings_.sched_end) - 1);
            self->settings_.sched_end[5] = '\0';
        }

        xSemaphoreGive(self->mutex_);
    }

    cJSON_Delete(root);

    const char* resp = "{\"status\":\"ok\"}";
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, resp, std::strlen(resp));
    return ESP_OK;
}

esp_err_t WebPanel::api_network_handler(httpd_req_t *req) {
    char buf[256];
    int total_len = req->content_len;

    if (total_len <= 0 || total_len >= static_cast<int>(sizeof(buf))) {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Nieprawidlowy rozmiar danych");
        return ESP_FAIL;
    }

    int received = httpd_req_recv(req, buf, total_len);
    if (received <= 0) return ESP_FAIL;
    buf[received] = '\0';

    ESP_LOGI(TAG, "Odebrano konfiguracje sieci: %s", buf);
    // Miejsce na zapis do NVS (nvs_flash) i esp_restart()

    const char* resp = "{\"status\":\"ok\"}";
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, resp, std::strlen(resp));
    return ESP_OK;
}

void WebPanel::start_webserver() {
    if (server_ != nullptr) return;

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();

    if (httpd_start(&server_, &config) == ESP_OK) {
        ESP_LOGI(TAG, "Serwer HTTP uruchomiony");

        httpd_uri_t uri_get = {};
        uri_get.uri      = "/";
        uri_get.method   = HTTP_GET;
        uri_get.handler  = get_index_handler;
        uri_get.user_ctx = this;
        httpd_register_uri_handler(server_, &uri_get);

        httpd_uri_t uri_status = {};
        uri_status.uri      = "/api/status";
        uri_status.method   = HTTP_GET;
        uri_status.handler  = api_status_handler;
        uri_status.user_ctx = this;
        httpd_register_uri_handler(server_, &uri_status);

        httpd_uri_t uri_settings = {};
        uri_settings.uri      = "/api/settings";
        uri_settings.method   = HTTP_POST;
        uri_settings.handler  = api_settings_handler;
        uri_settings.user_ctx = this;
        httpd_register_uri_handler(server_, &uri_settings);

        httpd_uri_t uri_network = {};
        uri_network.uri      = "/api/network";
        uri_network.method   = HTTP_POST;
        uri_network.handler  = api_network_handler;
        uri_network.user_ctx = this;
        httpd_register_uri_handler(server_, &uri_network);
    }
}