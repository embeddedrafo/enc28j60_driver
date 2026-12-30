#include "main.h"
#include <stdint.h>
#include "motor_control.h"

#include "net.h"
#include "tmc2209.h"

extern UART_HandleTypeDef huart1;
extern TIM_HandleTypeDef htim3;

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

void tim3_stop(void) {
    HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0);
}

void timer3_set_freq(uint16_t freq) {
    if (freq == 0) {
        tim3_stop();
        tmc2209_disable(&motorX);
        return;
    }

    if (freq < 16) {
        tmc2209_disable(&motorX);
        return;
    }

    if (freq > 25000) freq = 25000;

    tmc2209_enable(&motorX);

    uint32_t arr = (1000000U / freq) - 1;

    __HAL_TIM_SET_AUTORELOAD(&htim3, arr);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, (arr + 1) / 2);

    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
}

void udp_command(const uint8_t *data, uint16_t len) {
    if (len < 1) return;

    switch (data[0]) {
        case 0x01:
            tmc2209_enable(&motorX);
            break;
        case 0x02:
            tim3_stop();
            tmc2209_set_vactual(&motorX, 0);
            tmc2209_disable(&motorX);
            break;
        case 0x03:
            if (len >=3 ) {
                tmc2209_set_vactual(&motorX, 0);
                timer3_set_freq((uint16_t)(data[1]) << 8 |
                (uint16_t)(data[2]));
            }
            break;
        case 0x04:
            if (len >= 6) {
                tmc2209_set_current(&motorX,
                                    ((uint16_t)data[1] << 8) | data[2],
                                    ((uint16_t)data[3] << 8) | data[4],
                                    data[5]);
            }
            break;
        case 0x05:
            if (len >= 3) {
                tmc2209_set_ihold_delay(&motorX, ((uint16_t)data[1] << 8) |
                                                           (uint16_t)data[2]);
            }
            break;
        case 0x06:
            if (len >= 3) {
                tmc2209_set_irun(&motorX, ((uint16_t)data[1] << 8) |
                                               (uint16_t)data[2]);
            }
            break;
        case 0x07:
            if (len >= 3) {
                tmc2209_set_ihold(&motorX, ((uint16_t)data[1] << 8) |
                                               (uint16_t)data[2]);
            }
            break;
        case 0x08:
            if (len >= 2) {
                tmc2209_inverse_direction(&motorX, data[1]);
            }
            break;
        case 0x09:
            if (len >= 2) {
                tmc2209_set_chopper_mode(&motorX, data[1]);
            }
            break;
        case 0x0A:
            if (len >= 3) {
                tmc2209_set_microsteps(&motorX, data[1], data[2]);
            }
            break;
        case 0x0B:
            if (len >= 5) {
                tim3_stop();
                tmc2209_set_vactual(&motorX, (int32_t)(((uint32_t)data[1] << 24) |
                                                        (uint32_t)data[2] << 16  |
                                                        (uint32_t)data[3] << 8   |
                                                        (uint32_t)data[4]));
                tmc2209_enable(&motorX);
            }
            break;
        case 0x0C:
            tim3_stop();
            tmc2209_init_default(&motorX);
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
