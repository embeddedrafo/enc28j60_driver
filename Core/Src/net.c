#include "net.h"

static uint8_t pkt_cnt[2] = {0};
static uint8_t rx_data[256] = {0};
static uint8_t arp_answer[42] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                 0x02, 0x00, 0x00, 0x12, 0x34, 0x56,
                                 0x08, 0x06,
                                 0x00, 0x01,
                                 0x08, 0x00,
                                 0x06,
                                 0x04,
                                 0x00, 0x02,
                                 0x02, 0x00, 0x00, 0x12, 0x34, 0x56,
                                 10,10,10,35,
                                 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                 0x00, 0x00, 0x00, 0x00};

static uint8_t ping_answer[98] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                  0x02, 0x00, 0x00, 0x12, 0x34, 0x56,
                                  0x08, 0x00,
                                  0x45,
                                  0x00,
                                  0x00, 0x00,
                                  0x00, 0x00, 0x00, 0x00,
                                  0x00,
                                  0x01,
                                  0x00, 0x00,
                                  10, 10, 10, 35,
                                  0x00, 0x00, 0x00, 0x00,
                                  0x00,
                                  0x00,
                                  0x00, 0x00,
                                  0x00, 0x00,
                                  0x00, 0x00};

uint16_t checksum(const uint8_t *addr, uint16_t count) {
    uint32_t sum = 0;

    while (count > 1) {
        sum += ((uint16_t)addr[0] << 8) | addr[1];
        addr += 2;
        count -= 2;
    }

    if (count > 0) {
        sum += (uint16_t)addr[0] << 8;
    }

    while (sum >> 16) {
        sum = (sum & 0xFFFF) + (sum >> 16);
    }

    return (uint16_t)(~sum);
}

void net_poll(void) {

    enc28j60_set_bank(BLANK_1_MASK);
    enc28j60_read_reg(EPKTCNT, pkt_cnt);

    if (pkt_cnt[1]  > 0) {
        enc28j60_reading_received_packets(rx_data, 108);

        if (rx_data[18] == 0x08 && rx_data[19] == 0x00 && rx_data[29] == 0x01 &&
            rx_data[40] == 0x08 && rx_data[36] == 10 && rx_data[37] == 10 &&
            rx_data[38] == 10 && rx_data[39] == 35) {

            for (uint8_t i = 0; i < 6; i++) {
                ping_answer[i] = rx_data[i + 12];
            }

            for (uint8_t i = 15; i < 23; i++) {
                ping_answer[i] = rx_data[i + 6];
            }

            for (uint8_t i = 30; i < 34; i++) {
                ping_answer[i] = rx_data[i + 2];
            }

            for (uint8_t i = 38; i < 42; i++) {
                ping_answer[i] = rx_data[i + 6];
            }

            for (uint8_t i = 42; i < 98; i++) {
                ping_answer[i] = rx_data[i + 6];
            }

            ping_answer[24] = 0x00;
            ping_answer[25] = 0x00;
            uint16_t ip_crc = checksum(&ping_answer[14], 20);
            ping_answer[24] = ip_crc >> 8;
            ping_answer[25] = ip_crc & 0xFF;

            ping_answer[36] = 0x00;
            ping_answer[37] = 0x00;
            uint16_t icmp_crc = checksum(&ping_answer[34], 64);
            ping_answer[36] = icmp_crc >> 8;
            ping_answer[37] = icmp_crc & 0xFF;

            enc28j60_write_packets(ping_answer, 98);
            } else if ((rx_data[18] == arp_answer[12]) && (rx_data[19] == arp_answer[13]) &&
                (rx_data[44] == arp_answer[28]) &&
                (rx_data[45] == arp_answer[29]) &&
                (rx_data[46] == arp_answer[30]) &&
                (rx_data[47] == arp_answer[31]) ) {

                for (uint8_t i = 0; i < 6; i++) {
                    arp_answer[i] = rx_data[i + 6];
                }

                for (uint8_t i = 32; i < 38; i++) {
                    arp_answer[i] = rx_data[i - 26];
                }
                for (uint8_t i = 38; i < 42; i++) {
                    arp_answer[i] = rx_data[i - 4];
                }
                enc28j60_write_packets(arp_answer, 42);
          }
    }
}