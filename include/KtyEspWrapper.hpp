/*
moze to zrobic jako task i odczytywac temp odrazu???

*/
#pragma once



#include "kty81.h"
#include "ds18b20.h"
#include <cstdint>
#include "esp_adc/adc_oneshot.h"

class KtyEspWrapper{
private:
    uint8_t adcUnit_;
    uint8_t adcChannel_;
    int rawValue_;
    adc_oneshot_unit_handle_t adcHandle_;
    adc_cali_handle_t adcCaliHandle_;

    kty81_config_t config_;
    kty81_t dev_;
    uint32_t r_ref_ohm_;
    kty81_measure_mode_t mode_;
public:
    KtyEspWrapper(uint8_t adcUnit, uint8_t adcChanel, uint32_t r_ref_ohm, kty81_measure_mode_t mode);
    ~KtyEspWrapper();
    bool init();
    static bool read_boiler_mv(void  *ctx, uint32_t *out_mV);

    bool measure_temp(int16_t *temp);
    bool measure_temp_deg(int16_t *temp_deg);
};