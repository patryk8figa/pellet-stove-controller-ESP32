#pragma once

#include <cstdint>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "kty81.h"



class SysState {
public:
    int16_t boilerTemp = 0;
    float stoveTemp = 0;
    bool relayStatus = false;
    kty81_status_t status = KTY81_ERR_HW_READ;
    SemaphoreHandle_t SysStateMutex = nullptr;

    SysState() 
    {
        SysStateMutex = xSemaphoreCreateMutex();
    }

    SysState(const SysState&) = delete;
    SysState& operator=(const SysState&) = delete;
};




/*
class BoilerState {
public:
    int16_t boilerTemp = 0;
    float stoveTemp = 0;
    bool relayStatus = false;
    kty81_status_t status = KTY81_ERR_HW_READ;
    SemaphoreHandle_t ktySensorMutex = nullptr;

    BoilerState() 
    {
        ktySensorMutex = xSemaphoreCreateMutex();
    }

    BoilerState(const BoilerState&) = delete;
    BoilerState& operator=(const BoilerState&) = delete;
};
*/
/*
class StoveState{
public:
    float stoveTemp = 0;
    SemaphoreHandle_t ds18b20_Mutex = nullptr;
    StoveState()
    {
        ds18b20_Mutex = xSemaphoreCreateMutex();
    }
    StoveState(const StoveState&) = delete;
    StoveState& operator=(const StoveState&) = delete;
};
*/