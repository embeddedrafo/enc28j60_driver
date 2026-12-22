#include "enc28j60.h"

void cs_enable(void) {
    HAL_GPIO_WritePin(CS_GPIO_Port, CS_Pin, GPIO_PIN_RESET);
}

void cs_disable(void) {
    HAL_GPIO_WritePin(CS_GPIO_Port, CS_Pin, GPIO_PIN_SET);
}

/*for write to registers: WCR, BFS, BFC*/
void enc28j60_write_data(uint8_t opcode, uint8_t argument, uint8_t data) {
    uint8_t write_data[2] = { opcode | (argument & 0x1F), data };
    cs_enable();
    HAL_SPI_Transmit(&hspi1, write_data, 2, 30);
    cs_disable();
}

void enc28j60_read_reg(uint8_t argument, uint8_t data, uint8_t *rx_data) {
    uint8_t write_data[2] = { RCR | (argument & 0x1F), data };
    cs_enable();
    HAL_SPI_TransmitReceive(&hspi1, write_data, rx_data, 2, 30);
    cs_disable();
}

void enc28j60_system_reset(void) {
    cs_enable();
    uint8_t reset_data = 0b11111111;
    HAL_SPI_Transmit(&hspi1, &reset_data, 1, 30);
    cs_disable();
    HAL_Delay(2);
}

void enc28j60_set_bank(uint8_t mask) {
    enc28j60_write_data(BFC, ECON1, 0b00000011);
    enc28j60_write_data(BFS, ECON1, mask);
}