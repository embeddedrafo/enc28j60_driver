#ifndef ENC28J60_DRIVER_NET_H
#define ENC28J60_DRIVER_NET_H

#include "main.h"
#include "enc28j60.h"
#include <stdint.h>

#define RX_BUF_SIZE 512

void net_poll(void);

#endif //ENC28J60_DRIVER_NET_H