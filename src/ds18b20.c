

#include "oneWire.h"
#include "ds18b20.h"
#include <stdint.h>
#include <string.h>

#include "esp_log.h" //do wywalenia

#define ROM_BUFFER_SIZE 8
#define DATA_FRAME_SIZE 9
#define READ_ROM 0x33
#define MATCH_ROM 0x55
#define CONVERT_T 0x44
#define READ_SCRATCHPAD 0xBE
#define SKIP_ROM 0xCC

static const char *TAG = "MAIN"; //do wywalenia

uint8_t ds18b20_read_addr(uint8_t* rom_buffor)
{
    OW_Init();
    uint8_t crc = 0;
    if (OW_Reset() != SENSOR_OK) {
        return SENSOR_ERROR;
    }

    OW_WriteByte(READ_ROM);

    for (int i = 0;i<ROM_BUFFER_SIZE ; i++) {
        rom_buffor[i]=OW_ReadByte();
    }
    crc = OW_CRC8(rom_buffor, ROM_BUFFER_SIZE-1);
    if(crc==rom_buffor[ROM_BUFFER_SIZE-1])
    {
        return SENSOR_OK;
    }else {
        return SENSOR_ERROR;
    }
    

}

static uint8_t ds18b20_send_com(uint8_t* rom_buffor,uint8_t com)
{
    if(OW_Reset()!= SENSOR_OK) return SENSOR_ERROR;
    OW_WriteByte(MATCH_ROM);
    for(int i=0; i<ROM_BUFFER_SIZE; i++)
    {
        OW_WriteByte(rom_buffor[i]);
    }
    OW_WriteByte(com);
    return SENSOR_OK;
}

uint8_t ds18b20_start_measurement(uint8_t* rom_buffor)
{
    if(ds18b20_send_com(rom_buffor,CONVERT_T)!=SENSOR_OK) return SENSOR_ERROR;
    return SENSOR_OK;
}
uint8_t ds18b20_start_measurement_all()
{
    if(OW_Reset()!= SENSOR_OK) return SENSOR_ERROR;
    OW_WriteByte(SKIP_ROM);
    OW_WriteByte(CONVERT_T);
    return SENSOR_OK;
}

float ds18b20_get_temp(uint8_t* rom_buffor)
{
    uint8_t crc = 0;
    uint8_t scratchpad[9];
    int16_t temp = 0;
    if(ds18b20_send_com(rom_buffor,READ_SCRATCHPAD)!=SENSOR_OK) return 85.0f;
    for(int i=0; i<DATA_FRAME_SIZE; i++)
    {
        scratchpad[i]=OW_ReadByte();
    }
    crc = OW_CRC8(scratchpad, DATA_FRAME_SIZE-1);
    if(crc == scratchpad[DATA_FRAME_SIZE-1])
    {
        temp = (int16_t)((scratchpad[1] << 8) | scratchpad[0]);
       
        return (float)temp/16.0f;
    }else {
        ESP_LOGI(TAG,"ERROR TEMP");
        return 85.0f;
    }
}