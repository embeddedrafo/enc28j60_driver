#include "net.h"

udp_callback_t udp_callback = NULL;

#define RX_BUF_SIZE 1536

static const uint8_t ip_address[4] = {IP_ADDR};

static uint8_t pkt_cnt[2] = {0};
static uint8_t rx_data[RX_BUF_SIZE] = {0};
static uint8_t arp_answer[42] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                 MAC_ADDR,
                                 0x08, 0x06,
                                 0x00, 0x01,
                                 0x08, 0x00,
                                 0x06,
                                 0x04,
                                 0x00, 0x02,
                                 MAC_ADDR,
                                 IP_ADDR,
                                 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                 0x00, 0x00, 0x00, 0x00};

static uint8_t ping_answer[RX_BUF_SIZE] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                           MAC_ADDR,
                                           0x08, 0x00,
                                           0x45,
                                           0x00,
                                           0x00, 0x00,
                                           0x00, 0x00, 0x00, 0x00,
                                           0x00,
                                           0x01,
                                           0x00, 0x00,
                                           IP_ADDR,
                                           0x00, 0x00, 0x00, 0x00,
                                           0x00,
                                           0x00,
                                           0x00, 0x00,
                                           0x00, 0x00,
                                           0x00, 0x00};

static uint16_t checksum(const uint8_t *addr, uint16_t count) {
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

static void copy_bytes(uint8_t *dst, const uint8_t *src, uint16_t len) {
    for (uint16_t i = 0; i < len; i++) {
        dst[i] = src[i];
    }
}

static void handle_udp(void) {
    udp_callback(rx_data+48, (((uint16_t)rx_data[44] << 8) | rx_data[45]) - 8);
}

static void handle_ping(uint16_t packet_size) {

    copy_bytes(ping_answer, &rx_data[12], 6);
    copy_bytes(&ping_answer[15], &rx_data[21], 8);
    copy_bytes(&ping_answer[30], &rx_data[32], 4);
    copy_bytes(&ping_answer[38], &rx_data[44], packet_size - 38);

    ping_answer[24] = 0x00;
    ping_answer[25] = 0x00;
    uint16_t ip_crc = checksum(&ping_answer[14], 20);
    ping_answer[24] = ip_crc >> 8;
    ping_answer[25] = ip_crc & 0xFF;

    ping_answer[36] = 0x00;
    ping_answer[37] = 0x00;
    uint16_t icmp_crc = checksum(&ping_answer[34], packet_size - 34);
    ping_answer[36] = icmp_crc >> 8;
    ping_answer[37] = icmp_crc & 0xFF;

    enc28j60_write_packets(ping_answer, packet_size);
}

static void handle_arp(void) {
    copy_bytes(&arp_answer[0], &rx_data[12], 6);
    copy_bytes(&arp_answer[32], &rx_data[28], 6);
    copy_bytes(&arp_answer[38], &rx_data[34], 4);

    enc28j60_write_packets(arp_answer, 42);
}


void net_poll(void) {

    enc28j60_set_bank(BANK_1_MASK);
    enc28j60_read_reg(EPKTCNT, pkt_cnt);

    if (pkt_cnt[1]  > 0) {
        uint16_t packet_size = enc28j60_reading_received_packets(rx_data);

        if (rx_data[18] == 0x08 && rx_data[19] == 0x00 && rx_data[29] == 0x01 &&
            rx_data[40] == 0x08 && rx_data[36] == ip_address[0] && rx_data[37] == ip_address[1] &&
            rx_data[38] == ip_address[2] && rx_data[39] == ip_address[3]) {
            handle_ping(packet_size);
            } else if ((rx_data[18] == arp_answer[12]) && (rx_data[19] == arp_answer[13]) &&
                (rx_data[44] == arp_answer[28]) &&
                (rx_data[45] == arp_answer[29]) &&
                (rx_data[46] == arp_answer[30]) &&
                (rx_data[47] == arp_answer[31]) ) {
                handle_arp();
                } else if (rx_data[18] == 0x08 && rx_data[19] == 0x00 && rx_data[29] == 0x11 &&
                    rx_data[36] == ip_address[0] && rx_data[37] == ip_address[1] &&
                    rx_data[38] == ip_address[2] && rx_data[39] == ip_address[3] &&
                    rx_data[42] == (UDP_PORT >> 8) && rx_data[43] == (UDP_PORT & 0xFF)) {
                    handle_udp();
                }
    }
}