
#include "KtyEspWrapper.hpp"

KtyEspWrapper::KtyEspWrapper(uint8_t adcUnit, uint8_t adcChanel, uint32_t r_ref_ohm, kty81_measure_mode_t mode) : adcUnit_(adcUnit), adcChannel_(adcChanel), rawValue_(0), adcHandle_(nullptr), adcCaliHandle_(nullptr), r_ref_ohm_(r_ref_ohm), mode_(mode)
{
}

KtyEspWrapper::~KtyEspWrapper()
{
}

bool KtyEspWrapper::init()
{
    config_ = {
        .r_ref_ohm = r_ref_ohm_,
        .r_wire_offset_ohm = 0,
        .full_scale = 3300,
        .ema_shift = 3,
        .mode = mode_
    };
    adc_oneshot_unit_init_cfg_t initConfig = {
        .unit_id = static_cast<adc_unit_t>(adcUnit_)
    };
    if(ESP_OK != adc_oneshot_new_unit(&initConfig, &adcHandle_)){return false;}

    adc_oneshot_chan_cfg_t channelConfig = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT
    };

    if(ESP_OK != adc_oneshot_config_channel(adcHandle_, static_cast<adc_channel_t>(adcChannel_), &channelConfig)){return false;}


    if(kty81_init(&dev_, &config_, &KtyEspWrapper::read_boiler_mv, this) != KTY81_OK) 
    {
        return false;
    }

    adcCaliHandle_ = nullptr;

    #if ADC_CALI_SCHEME_CURVE_FITTING_SUPPORTED
        adc_cali_curve_fitting_config_t caliConfig = {
            .unit_id = static_cast<adc_unit_t>(adcUnit_),
            .chan = static_cast<adc_channel_t>(adcChannel_),
            .atten = ADC_ATTEN_DB_12,
            .bitwidth = ADC_BITWIDTH_DEFAULT
        };
        if (adc_cali_create_scheme_curve_fitting(&caliConfig, &adcCaliHandle_) != ESP_OK) 
        {
            adcCaliHandle_ = nullptr;
        }
    #elif ADC_CALI_SCHEME_LINE_FITTING_SUPPORTED
        adc_cali_line_fitting_config_t caliConfig = {
            .unit_id = static_cast<adc_unit_t>(adcUnit_),
            .atten = ADC_ATTEN_DB_12,
            .bitwidth = ADC_BITWIDTH_DEFAULT
        };
        if (adc_cali_create_scheme_line_fitting(&caliConfig, &adcCaliHandle_) != ESP_OK) 
        {
            adcCaliHandle_ = nullptr;
        }
    #endif

    /* KLUCZOWA LINIJKA: przekazujemy 'this' jako ctx! */
    if (kty81_init(&dev_, &config_, &KtyEspWrapper::read_boiler_mv, this) != KTY81_OK)
    {
        return false;
    }
    
    return true;
}


bool KtyEspWrapper::read_boiler_mv(void  *ctx, uint32_t *out_mV)
{
    auto *self = static_cast<KtyEspWrapper *>(ctx); //nakladka na pamiec ram zeby wiedziec gdzie lezy jaka zmienna w obiekcie
    if(self == nullptr || out_mV == nullptr){return false;}

    uint32_t sum_mV = 0;
    for(int i = 0; i < 32; i++)
    {
        int raw = 0;
        int mVolt = 0;
        if(adc_oneshot_read(self->adcHandle_, static_cast<adc_channel_t>(self->adcChannel_), &raw))
        {
            return false;
        }
        if(self->adcCaliHandle_ != nullptr)
        {
            if(adc_cali_raw_to_voltage(self->adcCaliHandle_, raw, &mVolt))
            {
                return false;
            }
        }
        else
        {
            mVolt = (raw * 3300) / 4095;
        }

        sum_mV += static_cast<uint32_t>(mVolt);
    }
    sum_mV = (sum_mV >> 5);
    *out_mV = sum_mV;
    return true;
}


bool KtyEspWrapper::measure_temp(int16_t *temp)
{
    if(0 == kty81_measure_temp_x10(&dev_, temp))
    {
        return true;
    }
    return false;

}

bool KtyEspWrapper::measure_temp_deg(int16_t *temp_dg)
{
    if(0 == kty81_measure_temp_x10(&dev_, temp_dg))
    {
        return true;
    }
    return false;

}

