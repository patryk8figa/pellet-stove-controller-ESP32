#ifndef WEBPANEL_HPP
#define WEBPANEL_HPP

#include "esp_log.h"
#include "esp_netif.h"
#include "esp_http_server.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include <cstdint>
#include <cstring>

struct SystemTelemetry {
    float temp_furnace      = -127.0f; // Temperatura wody w kotle [°C]
    float temp_boiler       = -127.0f; // Temperatura wody w bojlerze CWU [°C]

    // Przygotowane pod rozbudowę (wartości < -100 lub < 0 oznaczają brak czujnika -> "--")
    float temp_indoor       = -127.0f; // Temperatura w domu [°C]
    float humidity_indoor   = -1.0f;   // Wilgotność w domu [%]
    float temp_outdoor      = -127.0f; // Temperatura zewnętrzna [°C]

    bool  pump_boiler_on    = false;   // Stan pompy bojlera (CWU)
    bool  pump_co_on        = false;   // Przyszłość: pompa centralnego ogrzewania
    bool  burner_on         = false;   // Przyszłość: podajnik / dmuchawa
    bool  stm32_connected   = false;   // Przyszłość: status linku UART/SPI z STM32
};

struct SystemSettings {
    int   boiler_target     = 60;      // Docelowa temp. bojlera [°C] (wyłączenie pompy powyżej)
    int   furnace_min       = 65;      // Min. temp. pieca do załączenia pompy [°C]
    int   hysteresis        = 2;       // Histereza [°C] (zapobiega kłapaniu przekaźnika)
    int   overheat_temp     = 85;      // Próg awaryjnego zrzutu ciepła do bojlera [°C]
    bool  overheat_protect  = true;    // Ochrona przed przegrzaniem kotła
    int   pump_mode         = 0;       // 0 = AUTO, 1 = RĘCZNY ON, 2 = WYŁĄCZONY

    // Harmonogram pracy pieca
    bool  sched_enabled     = false;
    char  sched_start[6]    = "06:00"; // Format "HH:MM"
    char  sched_end[6]      = "22:00"; // Format "HH:MM"
};

class WebPanel {
private:
    static esp_err_t get_index_handler(httpd_req_t *req);
    static esp_err_t api_status_handler(httpd_req_t *req);
    static esp_err_t api_settings_handler(httpd_req_t *req);
    static esp_err_t api_network_handler(httpd_req_t *req);

    httpd_handle_t server_ = nullptr;
    SemaphoreHandle_t mutex_ = nullptr;
    bool wifiMode_ = false; // false = STA, true = AP

    SystemTelemetry telemetry_;
    SystemSettings settings_;

    static constexpr const char* TAG = "WEBPANEL";

public:
    static constexpr bool WiFi_AP  = true;
    static constexpr bool WiFi_STA = false;

    WebPanel();
    ~WebPanel();

    static void wifi_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data);
    bool init();
    void start_webserver();
    void setWifiMode(bool mode);

    // Bezpieczna wymiana danych z główną pętlą sterowania (lub UART z STM32)
    void updateTelemetry(const SystemTelemetry& data);
    SystemSettings getSettings();
    void setSettings(const SystemSettings& newSettings);
};

#endif