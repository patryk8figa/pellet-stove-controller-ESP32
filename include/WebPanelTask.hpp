#pragma once

#include "BaseTask.hpp"
#include "SysState.hpp"
#include "WebPanel.hpp"
#include <cstdint>

class WebPanelTask : public BaseTask {
private:
    SysState* state_;
    WebPanel* webPanel_;
    uint32_t updatePeriodMs_;

protected:
    void run() override;

public:
    WebPanelTask(SysState* state, WebPanel* webPanel, uint32_t updatePeriodMs = 500);
};
