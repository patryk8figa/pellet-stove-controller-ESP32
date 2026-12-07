

#include "StoveControlTask.hpp"
#include "hal/adc_types.h"

#include "esp_log.h" //do wywalenia

static const char *TAG = "MAIN"; //do wywalenia

StoveControlTask::StoveControlTask(SysState *SysState, gpio_num_t pin, uint8_t ktyAdcChannel) 
: state_(SysState), pin_(pin), KtySensor_(ADC_UNIT_1, ktyAdcChannel, 2200, KTY81_MODE_VOLTAGE_MV)
{
    
}

void StoveControlTask::gpio_relay_init()
{
    gpio_config_t io_conf;
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_OUTPUT;
    io_conf.pin_bit_mask = (1ULL << pin_);
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
    gpio_config(&io_conf);
    gpio_set_level(pin_, 0);
}

void StoveControlTask::boiler_pump()
{
    if(state_->stoveTemp >= 68.0f)
    {
        if(state_->boilerTemp < 40)
        {
            gpio_set_level(pin_, 1);
            ESP_LOGI(TAG,"RELAY ON");

        }
        if(state_->boilerTemp > 58)//albo65
        {
            gpio_set_level(pin_, 0);
            ESP_LOGI(TAG,"PUMP OFF");
        }
    }
    else if(state_->stoveTemp < 65.0f)
    {
        gpio_set_level(pin_, 0);
    }
}


/*
void StoveControlTask::boiler_pump()
{
    if(state_->stoveTemp >= 68.0f)
    {
        switch (boilerPumpFlag)
        {
        case STOP:
            {

            }
            break;
        
        default:
            break;
        }
    }
    else if(state_->stoveTemp < 65.0f)
    {
        gpio_set_level(pin_, 1);
    }
}
*/
void StoveControlTask::run()
{
    float stoveTemp = 0.0f;
    bool readOK = 0;
    gpio_relay_init();
    
    ds18b20_read_addr(ds18b20addr_.data());
    KtySensor_.init();
    
    for(;;)
    {
        if(xSemaphoreTake(state_->SysStateMutex, portMAX_DELAY))
        {
            if(REQUEST == ds18b20Flag_)
            {
                if(SENSOR_OK == ds18b20_start_measurement(ds18b20addr_.data()))
                {
                    ds18b20Flag_ = READ_TEMP;
                    ESP_LOGI(TAG,"pomiar ds18b20");
                }
                //ESP_LOGI(TAG,"pomiar ds18b20");
            }
            else if(READ_TEMP == ds18b20Flag_)
            {
                state_->stoveTemp = ds18b20_get_temp(ds18b20addr_.data());
                KtySensor_.measure_temp_deg((int16_t*)(&(state_->boilerTemp))); //poprawic i lepiej zrobic zmienne lokalne dla tych danych z mutex
                ds18b20Flag_ = REQUEST;
                //ESP_LOGI(TAG, "Temperatura wynosi: %.2f C", state_->stoveTemp);
            }

            boiler_pump();

            xSemaphoreGive(state_->SysStateMutex);
        }
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

