#include "BaseTask.hpp"

void BaseTask::taskWrapper(void* arg)
{
    auto* instance = static_cast<BaseTask*>(arg);
    instance->run();
    instance->running_ = false;
    instance->taskHandle_ = nullptr;
    vTaskDelete(nullptr);
}

BaseTask::~BaseTask()
{
    stop();
}

bool BaseTask::start(const char* name, uint32_t stackSize, UBaseType_t priority, BaseType_t coreId)
{
    if (taskHandle_ != nullptr) return false;

    running_ = true;
    BaseType_t res = xTaskCreatePinnedToCore(
        taskWrapper,
        name,
        stackSize,
        this,
        priority,
        &taskHandle_,
        coreId
    );

    if (res != pdPASS) {
        running_ = false;
        taskHandle_ = nullptr;
        return false;
    }
    return true;
}

void BaseTask::stop()
{
    running_ = false;
    if (taskHandle_ != nullptr) {
        vTaskDelete(taskHandle_);
        taskHandle_ = nullptr;
    }
}