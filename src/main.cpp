#include <cstdio>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "oneWire.h"
#include "SysState.hpp"
#include "StoveControlTask.hpp"
#include "WebPanel.hpp"
#include "WebPanelTask.hpp"

static const char *TAG = "MAIN";

extern "C" void app_main(void)
{
    
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    
    static SysState sysState;
    
    static WebPanel webPanel;
    webPanel.setWifiMode(WebPanel::WiFi_STA); // albo WebPanel::WiFi_AP
    if (!webPanel.init())
    {
        ESP_LOGE(TAG, "nie udalo sie zainicjalizowac WebPanel!");
    }
    
   
    static StoveControlTask stoveTask(&sysState, GPIO_NUM_4, ADC_CHANNEL_5);
    if (!stoveTask.start("StoveCtrl", 4096, 5, tskNO_AFFINITY))
    {
        ESP_LOGE(TAG, "nie udalo sie utworzyc StoveControlTask!");
    }
    
    static WebPanelTask webPanelTask(&sysState, &webPanel, 500);
    if (!webPanelTask.start("WebPanelTask", 4096, 3, tskNO_AFFINITY))
    {
        ESP_LOGE(TAG, "nie udalo sie utworzyc WebPanelTask!");
    }
    
    ESP_LOGI(TAG, "sys running");
    
}

