#include "enc28j60.h"

static const uint8_t mac[6] = {MAC_ADDR};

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

void enc28j60_read_reg(uint8_t argument, uint8_t *rx_data) {
    uint8_t write_data[2] = { RCR | (argument & 0x1F), 0x00 };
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

void enc28j60_write_reg16(uint8_t opcode, uint8_t argumentl, uint8_t argumenth, uint16_t data) {
    enc28j60_write_data(opcode, argumentl, data & 0xFF);
    enc28j60_write_data(opcode, argumenth, (data >> 8) & 0xFF);
}

void enc28j60_write_phy(uint8_t phy_reg, uint16_t data) {
    enc28j60_set_bank(BANK_2_MASK);
    enc28j60_write_data(WCR, MIREGADR, phy_reg);
    enc28j60_write_reg16(WCR, MIWRL, MIWRH, data);
    HAL_Delay(2);
}

void enc28j60_init(void) {
    /*Receive Buffer*/
    enc28j60_set_bank(BANK_0_MASK);
    enc28j60_write_reg16(WCR, ERXSTL, ERXSTH, 0x0000);
    enc28j60_write_reg16(WCR, ERXNDL, ERXNDH, 0x19FF);
    enc28j60_write_reg16(WCR, ERXRDPTL, ERXRDPTH, 0x0000);

    /*Receive Filters*/
    enc28j60_set_bank(BANK_1_MASK);
    enc28j60_write_data(WCR, ERXFCON, 0b10100001);

    /*MAC Initialization Settings*/
    enc28j60_set_bank(BANK_2_MASK);
    enc28j60_write_data(WCR, MACON1, 0b00001101);
    enc28j60_write_data(WCR, MACON3, 0b00110011);
    enc28j60_write_data(WCR, MACON4, 0b01000000);
    enc28j60_write_reg16(WCR, MAMXFLL, MAMXFLH, 0x05EE);
    enc28j60_write_data(WCR, MABBIPG, 0x15);
    enc28j60_write_data(WCR, MAIPGL, 0x12);

    /*Set local MAC address: 02:00:00:12:34:56*/
    enc28j60_set_bank(BANK_3_MASK);
    enc28j60_write_data(WCR, MAADR1, mac[0]);
    enc28j60_write_data(WCR, MAADR2, mac[1]);
    enc28j60_write_data(WCR, MAADR3, mac[2]);
    enc28j60_write_data(WCR, MAADR4, mac[3]);
    enc28j60_write_data(WCR, MAADR5, mac[4]);
    enc28j60_write_data(WCR, MAADR6, mac[5]);

    /*PHY Initialization Settings*/
    enc28j60_write_phy(PHCON1, 0x100);

    /*Enable RXEN*/
    enc28j60_write_data(BFS, ECON1, 0b00000100);
}

/* ENC28J60 rx_data buffer layout (6-byte header + Ethernet frame):
 * [0..1]  Next Packet Pointer (little-endian)
 * [2..3]  Received Byte Count (little-endian, INCLUDES 4-byte trailing CRC)
 * [4..5]  Receive Status Vector flags (bit 23 = Received Ok)
 * [6..]   Raw Ethernet frame (14-byte MAC header + IPv4 + ICMP/UDP)
 */

uint16_t enc28j60_reading_received_packets(uint8_t *rx_data) {
    static uint16_t next_packet_ptr = 0x0000;
    enc28j60_set_bank(BANK_0_MASK);
    enc28j60_write_reg16(WCR, ERDPTL, ERDPTH, next_packet_ptr);
    uint8_t write_data[1] = {RBM};
    cs_enable();
    HAL_SPI_Transmit(&hspi1,write_data, 1, 30);
    HAL_SPI_Receive(&hspi1,rx_data, 6, 30);
    uint16_t packet_size = ((uint16_t)rx_data[3] << 8) | rx_data[2];
    HAL_SPI_Receive(&hspi1,&rx_data[6], packet_size, 30);
    cs_disable();
    next_packet_ptr = rx_data[0] | ((uint16_t)rx_data[1] << 8);
    if (next_packet_ptr == 0x0000) {
        enc28j60_write_reg16(WCR, ERXRDPTL, ERXRDPTH, 0x19FF);
    } else {
        enc28j60_write_reg16(WCR, ERXRDPTL, ERXRDPTH, next_packet_ptr - 1);
    }
    enc28j60_write_data(BFS, ECON2, 0b01000000);
    return packet_size - 4;
}

void enc28j60_write_packets(uint8_t *tx_data, uint16_t size) {
    enc28j60_set_bank(BANK_0_MASK);
    enc28j60_write_reg16(WCR, ETXSTL, ETXSTH, 0x1A00);
    enc28j60_write_reg16(WCR, EWRPTL, EWRPTH, 0x1A00);
    uint8_t write_command[2] = {WBM, 0x00};
    cs_enable();
    HAL_SPI_Transmit(&hspi1,write_command, 2, 30);
    HAL_SPI_Transmit(&hspi1,tx_data, size, 30);
    cs_disable();
    enc28j60_write_reg16(WCR, ETXNDL, ETXNDH, 0x1A00 + size);
    enc28j60_write_data(BFS, ECON1, 0b00001000);
}