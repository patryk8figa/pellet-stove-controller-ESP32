#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <atomic>
#include <cstdint>

class BaseTask {
private:
    TaskHandle_t taskHandle_ = nullptr;
    static void taskWrapper(void* arg);

protected:
    std::atomic<bool> running_{false};
    virtual void run() = 0;

public:
    BaseTask() = default;
    virtual ~BaseTask();

    bool start(const char* name, uint32_t stackSize = 4096, UBaseType_t priority = 2, BaseType_t coreId = 1);
    void stop();
};