#include "oneWire.h"
#include "freertos/FreeRTOS.h"
#include "esp_err.h"
#include <stdbool.h>

#define OW_TIMEOUT_TICKS    pdMS_TO_TICKS(20)

void OW_Init(void)
{
    static bool initialized = false;
    if (initialized)
    {
        return;
    }

    const uart_config_t uart_cfg = {
        .baud_rate  = 115200,
        .data_bits  = UART_DATA_8_BITS,
        .parity     = UART_PARITY_DISABLE,
        .stop_bits  = UART_STOP_BITS_1,
        .flow_ctrl  = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT, // W starszym IDF 4.x uzyj UART_SCLK_APB
    };

    // rx_buffer_size > 128 (sprzetowe FIFO), tx_buffer_size = 0 (bez bufora TX)
    ESP_ERROR_CHECK(uart_driver_install(OW_UART_NUM, 256, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(OW_UART_NUM, &uart_cfg));

    // Musi byc PRZED uart_set_pin(): gpio_set_direction() resetuje wyjscie w GPIO Matrix
    ESP_ERROR_CHECK(gpio_set_direction(OW_GPIO_PIN, GPIO_MODE_INPUT_OUTPUT_OD));
    ESP_ERROR_CHECK(gpio_set_pull_mode(OW_GPIO_PIN, GPIO_PULLUP_ONLY));

    // Mapowanie TX i RX na jeden fizyczny pin przez GPIO Matrix (zachowuje Open-Drain)
    ESP_ERROR_CHECK(uart_set_pin(OW_UART_NUM, OW_GPIO_PIN, OW_GPIO_PIN,
                                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

    // Natychmiastowe przekazanie pojedynczego bajtu z FIFO do bufora RX
    ESP_ERROR_CHECK(uart_set_rx_full_threshold(OW_UART_NUM, 1));

    initialized = true;
}

static uint8_t OW_TransferByte(uint8_t tx_byte)
{
    uint8_t rx_byte = 0x00;

    uart_flush_input(OW_UART_NUM);
    uart_write_bytes(OW_UART_NUM, (const char *)&tx_byte, 1);
    uart_wait_tx_done(OW_UART_NUM, OW_TIMEOUT_TICKS);

    int len = uart_read_bytes(OW_UART_NUM, &rx_byte, 1, OW_TIMEOUT_TICKS);
    return (len == 1) ? rx_byte : 0x00;
}

uint8_t OW_Reset(void)
{
    uart_wait_tx_done(OW_UART_NUM, OW_TIMEOUT_TICKS);
    uart_set_baudrate(OW_UART_NUM, 9600);

    uint8_t rx_byte = OW_TransferByte(0xF0);

    uart_set_baudrate(OW_UART_NUM, 115200);

    // 0xF0 = brak odpowiedzi, 0x00 = zwarcie linii danych do GND
    return (rx_byte != 0xF0 && rx_byte != 0x00) ? 1 : 0;
}

void OW_WriteBit(uint8_t bit)
{
    OW_TransferByte(bit ? 0xFF : 0x00);
}

uint8_t OW_ReadBit(void)
{
    return (OW_TransferByte(0xFF) == 0xFF) ? 1 : 0;
}

void OW_WriteByte(uint8_t byte)
{
    for (int i = 0; i < 8; i++)
    {
        OW_WriteBit((byte >> i) & 0x01);
    }
}

uint8_t OW_ReadByte(void)
{
    uint8_t byte = 0;
    for (int i = 0; i < 8; i++)
    {
        if (OW_ReadBit())
        {
            byte |= (1 << i);
        }
    }
    return byte;
}

uint8_t OW_CRC8(const uint8_t *data, uint8_t len)
{
    uint8_t crc = 0;

    for (uint8_t i = 0; i < len; i++)
    {
        uint8_t in_byte = data[i];
        for (uint8_t j = 0; j < 8; j++)
        {
            uint8_t mix = (crc ^ in_byte) & 0x01;
            crc >>= 1;
            if (mix) crc ^= 0x8C;
            in_byte >>= 1;
        }
    }
    return crc;
}