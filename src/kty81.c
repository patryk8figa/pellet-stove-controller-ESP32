#include "kty81.h"
#include <stddef.h>

#define KTY_R_START_OHM   1408UL
#define KTY_R_STEP_SHIFT  7U
#define KTY_R_STEP_MASK   0x7FUL
#define KTY_R_MAX_OHM     3840UL

static const int16_t kty81_210_lut_x10[] = {
    -168, -69, 25, 114, 200, 282, 361, 437, 511, 582,
     651, 718, 783, 846, 908, 968, 1027, 1084, 1140, 1195
};

kty81_status_t kty81_init(kty81_t *dev, const kty81_config_t *cfg, kty81_read_fn_t read_fn, void *hw_ctx) 
{
    if (dev == NULL || cfg == NULL || read_fn == NULL || cfg->r_ref_ohm == 0UL || cfg->full_scale == 0UL)
    {
        return KTY81_ERR_INVALID_ARG;
    }
    dev->cfg = *cfg;
    dev->read_fn = read_fn;
    dev->hw_ctx = hw_ctx;
    dev->filtered_temp_x10 = 0;
    dev->filter_initialized = false;
    return KTY81_OK;
}

static kty81_status_t ohm_to_temp_x10(uint32_t r_ohm, int16_t *out_temp_x10) 
{
    if (r_ohm < KTY_R_START_OHM) 
    {
        return KTY81_ERR_SHORT_CIRCUIT;
    }
    if (r_ohm >= KTY_R_MAX_OHM) 
    {
        return KTY81_ERR_OPEN_CIRCUIT;
    }

    uint32_t offset = r_ohm - KTY_R_START_OHM;
    uint32_t idx    = offset >> KTY_R_STEP_SHIFT;
    int32_t  rem    = (int32_t)(offset & KTY_R_STEP_MASK);

    int32_t t_low  = kty81_210_lut_x10[idx];
    int32_t t_high = kty81_210_lut_x10[idx + 1U];
    int32_t delta  = (((t_high - t_low) * rem) + 64) >> KTY_R_STEP_SHIFT;

    *out_temp_x10 = (int16_t)(t_low + delta);
    return KTY81_OK;
}

kty81_status_t kty81_measure_temp_x10(kty81_t *dev, int16_t *out_temp_x10) 
{
    if (dev == NULL || out_temp_x10 == NULL || dev->read_fn == NULL)
    {
        return KTY81_ERR_INVALID_ARG;
    }

    uint32_t val = 0;
    if (!dev->read_fn(dev->hw_ctx, &val)) 
    {
        return KTY81_ERR_HW_READ;
    }

    if (val >= dev->cfg.full_scale) 
    {
        return KTY81_ERR_OPEN_CIRCUIT;
    }
    if (val == 0UL) 
    {
        return KTY81_ERR_SHORT_CIRCUIT;
    }

    /* R_kty = R_ref * val / (full_scale - val) */
    uint64_t r_calc = ((uint64_t)dev->cfg.r_ref_ohm * (uint64_t)val) / (uint64_t)(dev->cfg.full_scale - val);
    int32_t r_comp = (int32_t)r_calc - dev->cfg.r_wire_offset_ohm;

    if (r_comp < 0) 
    {
        return KTY81_ERR_SHORT_CIRCUIT;
    }

    int16_t raw_temp_x10 = 0;
    kty81_status_t st = ohm_to_temp_x10((uint32_t)r_comp, &raw_temp_x10);
    if (st != KTY81_OK) 
    {
        /* Przy awarii czujnika resetujemy filtr, aby po naprawie nie ciągnął starej wartości */
        dev->filter_initialized = false;
        return st;
    }

    /* Filtracja EMA na przesunięciach bitowych */
    if (!dev->filter_initialized || dev->cfg.ema_shift == 0U) 
    {
        dev->filtered_temp_x10 = raw_temp_x10;
        dev->filter_initialized = true;
    } 
    else 
    {
        dev->filtered_temp_x10 += ((int32_t)raw_temp_x10 - dev->filtered_temp_x10) >> dev->cfg.ema_shift;
    }

    *out_temp_x10 = (int16_t)dev->filtered_temp_x10;
    return KTY81_OK;
}

kty81_status_t kty81_measure_temp_deg(kty81_t *dev, int16_t *out_temp_deg)
{
    int16_t t_x10 = 0;
    kty81_status_t st = kty81_measure_temp_x10(dev, &t_x10);
    if (st != KTY81_OK) 
    {
        return st;
    }
    *out_temp_deg = (t_x10 >= 0) ? ((t_x10 + 5) / 10) : ((t_x10 - 5) / 10);
    return KTY81_OK;
}