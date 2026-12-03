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

    uint8_t ds18b20Flag_;
    typedef enum {REQUEST = 0, READ_TEMP = 1} ds18b20_state_machine_t;
    typedef enum {STOP = 0, WORKING = 1} boilerPump_state_t;
    boilerPump_state_t boilerPumpFlag;
protected:
    void run() override;
    
public:
    void gpio_relay_init();
    void boiler_pump();
    StoveControlTask(SysState *SysState, gpio_num_t pin, uint8_t ktyAdcChannel); //piny sysstate piny 
    //using RomAddress = std::array<uint8_t,8>;

    
};

