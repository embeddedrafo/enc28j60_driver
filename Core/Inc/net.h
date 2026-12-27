#ifndef ENC28J60_DRIVER_NET_H
#define ENC28J60_DRIVER_NET_H

#include "main.h"
#include "enc28j60.h"
#include <stdint.h>
#include "net_config.h"

void net_poll(void);
typedef void (*udp_callback_t)(const uint8_t *data, uint16_t len);
extern udp_callback_t udp_callback;

#endif //ENC28J60_DRIVER_NET_H