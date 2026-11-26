#pragma once

#include "BaseTask.hpp"
#include <array>

class StoveControlTask : public BaseTask {
private:
    std::array<uint8_t,8> ds18b20addr_;
    
public:
    using RomAddress = std::array<uint8_t,8>;

protected:
    void run() override;
    
};