#pragma once

#include "BaseTask.hpp"
#include <array>
#include "SysState.hpp"
#include "KtyEspWrapper.hpp"
#include "driver/gpio.h"


class StoveControlTask : public BaseTask {
private:
    std::array<uint8_t,8> ds18b20addr_;
    SysState *state_;
    gpio_num_t pin_;
    KtyEspWrapper KtySensor_;


protected:
    void run() override;
    
public:
    StoveControlTask(SysState *SysState, gpio_num_t pin, uint8_t ktyAdcChannel); //piny sysstate piny 
    using RomAddress = std::array<uint8_t,8>;

    bool boiler_pump(float *stoveTemp, float *boilerTemp);
};

