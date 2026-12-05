#include "WebPanelTask.hpp"

WebPanelTask::WebPanelTask(SysState* state, WebPanel* webPanel, uint32_t updatePeriodMs)
    : state_(state), webPanel_(webPanel), updatePeriodMs_(updatePeriodMs)
{
}

void WebPanelTask::run()
{
    while (running_)
    {
        if (state_ != nullptr && webPanel_ != nullptr && state_->SysStateMutex != nullptr)
        {
            SystemTelemetry tel;
            bool copied = false;

            if (xSemaphoreTake(state_->SysStateMutex, pdMS_TO_TICKS(100)) == pdTRUE)
            {
                tel.temp_furnace   = state_->stoveTemp;
                tel.temp_boiler    = static_cast<float>(state_->boilerTemp);
                tel.pump_boiler_on = state_->relayStatus;
                xSemaphoreGive(state_->SysStateMutex);
                copied = true;
            }

            if (copied)
            {
                webPanel_->updateTelemetry(tel);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(updatePeriodMs_));
    }
}
