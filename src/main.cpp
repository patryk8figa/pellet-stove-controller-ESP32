#include <cstdio>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "oneWire.h"

static const char *TAG = "MAIN";

extern "C" void app_main(void)
{
    OW_Init();

    while (true)
    {
        if (OW_Reset())
        {
            ESP_LOGI(TAG, "DS18B20 obecny na magistrali");
        }
        else
        {
            ESP_LOGW(TAG, "Brak odpowiedzi czujnika");
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

