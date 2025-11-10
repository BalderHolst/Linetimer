#ifndef __LWIPOPTS_H__
#define __LWIPOPTS_H__

// Use Pico SDK supplied lwIP configuration as a base
#include "lwipopts_examples_common.h"

// Enable the features we need for a basic HTTP server
#define NO_SYS                          1
#define LWIP_SOCKET                     0
#define LWIP_NETCONN                    0
#define LWIP_STATS                      0

// Reduce memory usage for embedded footprint
#define MEM_SIZE                        4000
#define TCP_MSS                         1460
#define TCP_SND_BUF                     (2 * TCP_MSS)
#define TCP_WND                         (2 * TCP_MSS)

#define LWIP_TCP_KEEPALIVE              1

// Enable DHCP server for access point mode
#define LWIP_DHCP                       1
#define LWIP_DNS                        1

#endif /* __LWIPOPTS_H__ */

