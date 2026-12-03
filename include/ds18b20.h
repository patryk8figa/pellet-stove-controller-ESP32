#ifndef DS18B20_H
#define DS18B20_H

#include <stdint.h>



#ifdef __cplusplus
extern "C" {
#endif

typedef enum{
    SENSOR_ERROR = 0,
    SENSOR_OK    = 1

}ds18b20_state_t;

//HAL_StatusTypeDef ds18b20_init();
uint8_t ds18b20_read_addr(uint8_t* rom_buffor);
uint8_t ds18b20_start_measurement(uint8_t* rom_buffor);
uint8_t ds18b20_start_measurement_all();
float ds18b20_get_temp(uint8_t* rom_buffor);


#ifdef __cplusplus
}
#endif

#endif //DS18B20_H