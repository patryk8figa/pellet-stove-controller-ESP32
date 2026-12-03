

#include "StoveControlTask.hpp"

StoveControlTask::StoveControlTask(SysState *SysState, gpio_num_t pin, uint8_t ktyAdcChannel) : state_(SysState) ,pin_(pin)
{
    
}

void StoveControlTask::run()
{
    float stoveTemp = 0.0f;
    bool readOK = 0;

    for(;;)
    {

    }
}