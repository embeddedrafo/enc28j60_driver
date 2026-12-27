#ifndef ENC28J60_DRIVER_ENC28J60_H
#define ENC28J60_DRIVER_ENC28J60_H

#include "main.h"
#include <stdint.h>
#include "net_config.h"

/*Opcode*/
#define RCR 0b00000000
#define RBM 0b00111010
#define WCR 0b01000000
#define WBM 0b01111010
#define BFS 0b10000000
#define BFC 0b10100000
#define SRC 0b11111111

/*CONTROL REGISTER*/
#define ECON2    0x1E
#define ECON1    0x1F

/*Bank 0*/
#define ERDPTL   0x00
#define ERDPTH   0x01
#define EWRPTL   0x02
#define EWRPTH   0x03
#define ETXSTL   0x04
#define ETXSTH   0x05
#define ETXNDL   0x06
#define ETXNDH   0x07
#define ERXSTL   0x08
#define ERXSTH   0x09
#define ERXNDL   0x0A
#define ERXNDH   0x0B
#define ERXRDPTL 0x0C
#define ERXRDPTH 0x0D

/*Bank 1*/
#define ERXFCON  0x18
#define EPKTCNT  0x19

/*Bank 2*/
#define MACON1   0x00
#define MACON3   0x02
#define MACON4   0x03
#define MAMXFLL  0x0A
#define MAMXFLH  0x0B
#define MABBIPG  0x04
#define MAIPGL   0x06
#define MIREGADR 0x14
#define MIWRL    0x16
#define MIWRH    0x17

/*Bank 3*/
#define EREVID   0x12
#define MAADR5   0x00
#define MAADR6   0x01
#define MAADR3   0x02
#define MAADR4   0x03
#define MAADR1   0x04
#define MAADR2   0x05

/*PHY REGISTER*/
#define PHCON1   0x00

/*BSEL1:BSEL0: Bank Select bitmask*/
#define BANK_0_MASK 0b00000000
#define BANK_1_MASK 0b00000001
#define BANK_2_MASK 0b00000010
#define BANK_3_MASK 0b00000011

extern SPI_HandleTypeDef hspi1;

void enc28j60_system_reset(void);
void enc28j60_set_bank(uint8_t mask);
void enc28j60_write_data(uint8_t opcode, uint8_t argument, uint8_t data);
void enc28j60_read_reg(uint8_t argument, uint8_t *rx_data);
void enc28j60_init(void);
uint16_t enc28j60_reading_received_packets(uint8_t *rx_data);
void enc28j60_write_packets(uint8_t *tx_data, uint16_t size);

#endif //ENC28J60_DRIVER_ENC28J60_H