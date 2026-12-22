#ifndef ENC28J60_DRIVER_ENC28J60_H
#define ENC28J60_DRIVER_ENC28J60_H

#include "main.h"
#include <stdint.h>

/*Opcode*/
#define RCR 0b00000000
#define RBM 0b00111010
#define WCR 0b01000000
#define WBM 0b01111010
#define BFS 0b10000000
#define BFC 0b10100000
#define SRC 0b11111111

/*CONTROL REGISTER*/
#define ECON1  0b11111
#define EREVID 0b10010

/*BSEL1:BSEL0: Bank Select bitmask*/
#define BLANK_0_MASK 0b00000000
#define BLANK_1_MASK 0b00000001
#define BLANK_2_MASK 0b00000010
#define BLANK_3_MASK 0b00000011

extern SPI_HandleTypeDef hspi1;

void cs_enable(void);
void cs_disable(void);
void enc28j60_system_reset(void);
void enc28j60_set_bank(uint8_t mask);
void enc28j60_write_data(uint8_t opcode, uint8_t argument, uint8_t data);
void enc28j60_read_reg(uint8_t argument, uint8_t data, uint8_t *rx_data);

#endif //ENC28J60_DRIVER_ENC28J60_H