#include "main.h"
#include <stdint.h>
#include "motor_control.h"

#include "net.h"
#include "tmc2209.h"

extern UART_HandleTypeDef huart1;

static tmc2209_t motorX;

uint8_t send_array(uint8_t *arr, uint8_t size);
uint8_t receive_array(uint8_t *arr, uint8_t size);
void udp_command(const uint8_t *data, uint16_t len);

uint8_t send_array(uint8_t *arr, uint8_t size){
    HAL_HalfDuplex_EnableTransmitter(&huart1);
    HAL_UART_Transmit(&huart1, (uint8_t *)arr, size, 10);
    HAL_HalfDuplex_EnableReceiver(&huart1);
    return 0;
}

uint8_t receive_array(uint8_t *arr, uint8_t size){
    HAL_HalfDuplex_EnableReceiver(&huart1);
    HAL_UART_Receive(&huart1, (uint8_t *)arr, size, 10);
    return 0;
}

void udp_command(const uint8_t *data, uint16_t len) {
    if (len < 1) return;

    switch (data[0]) {
        case 0x01:
            tmc2209_enable(&motorX);
            break;
        case 0x02:
            tmc2209_disable(&motorX);
            break;
        case 0x03:
            if (len >= 5) {
                tmc2209_set_vactual(&motorX, (int32_t)(((uint32_t)data[1] << 24) |
                                                        (uint32_t)data[2] << 16  |
                                                        (uint32_t)data[3] << 8   |
                                                        (uint32_t)data[4]));
            }
            break;
        case 0x04:
            break;
    }
}

void motor_control_init(void) {
    udp_callback = udp_command;

    motorX.addr = UART_ADDRESS_0;
    motorX.send = send_array;
    motorX.receive = receive_array;

    tmc2209_init_default(&motorX);
}
