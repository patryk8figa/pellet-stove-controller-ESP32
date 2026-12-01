#ifndef KTY81_H
#define KTY81_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    KTY81_OK = 0,
    KTY81_ERR_INVALID_ARG,
    KTY81_ERR_HW_READ,       /**< Błąd sprzętowy odczytu z ADC */
    KTY81_ERR_SHORT_CIRCUIT, /**< Zwarcie przewodów */
    KTY81_ERR_OPEN_CIRCUIT   /**< Przerwa w obwodzie */
} kty81_status_t;

typedef enum {
    KTY81_MODE_RATIOMETRIC_RAW = 0, /**< Wejście zwraca surowy ADC (0 .. full_scale), idealne dla STM32/AVR */
    KTY81_MODE_VOLTAGE_MV           /**< Wejście zwraca skalibrowane napięcie [mV], idealne dla ESP32 */
} kty81_measure_mode_t;

/**
 * @brief Typ funkcji zwrotnej (callback) odczytującej wartość z warstwy sprzętowej.
 *
 * @param[in]  ctx       Wskaźnik kontekstu użytkownika (np. uchwyt ADC z ESP-IDF lub HAL STM32).
 * @param[out] out_value Odczytana wartość (surowy kod ADC lub napięcie w mV zależnie od trybu).
 * @return true jeśli odczyt się powiódł, false w przypadku błędu ADC.
 */
typedef bool (*kty81_read_fn_t)(void *ctx, uint32_t *out_value);

typedef struct {
    uint32_t r_ref_ohm;          /**< Rezystor górny dzielnika [Ω] (np. 2200) */
    int32_t  r_wire_offset_ohm;  /**< Kompensacja rezystancji kabla [Ω] */
    uint32_t full_scale;         /**< ADC_MAX (np. 4095) dla trybu RAW lub V_SUPPLY [mV] (np. 3300) dla VOLTAGE */
    uint8_t  ema_shift;          /**< Siła filtra EMA: 0 = brak filtra, 2 = 1/4, 3 = 1/8 (zalecane) */
    kty81_measure_mode_t mode;   /**< Tryb pomiaru (ratiometryczny vs napięciowy) */
} kty81_config_t;

typedef struct {
    kty81_config_t  cfg;
    kty81_read_fn_t read_fn;
    void           *hw_ctx;
    int32_t         filtered_temp_x10;
    bool            filter_initialized;
} kty81_t;

/**
 * @brief Inicjalizuje instancję czujnika KTY81-210.
 */
kty81_status_t kty81_init(kty81_t *dev, const kty81_config_t *cfg, kty81_read_fn_t read_fn, void *hw_ctx);

/**
 * @brief Wykonuje pełny cykl: odczyt z ADC (przez wskaźnik funkcji) -> przeliczenie -> filtracja EMA.
 * @param[out] out_temp_x10 Temperatura w 0.1°C (np. 415 = 41.5°C).
 */
kty81_status_t kty81_measure_temp_x10(kty81_t *dev, int16_t *out_temp_x10);

/**
 * @brief Zwraca temperaturę zaokrągloną do pełnych stopni Celsjusza (np. 42).
 */
kty81_status_t kty81_measure_temp_deg(kty81_t *dev, int16_t *out_temp_deg);

#ifdef __cplusplus
}
#endif

#endif /* KTY81_H */