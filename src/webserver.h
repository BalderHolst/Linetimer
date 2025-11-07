#ifndef WEBSERVER_H
#define WEBSERVER_H

#include "lwip/ip_addr.h"
#include "dhcpserver.h"

#define AP_SSID "PicoW_AP"
#define AP_PASSWORD "12345678"

static const char http_hdr[] =
    "HTTP/1.1 200 OK\r\n"
    "Content-Type: text/plain\r\n"
    "Connection: close\r\n\r\n";

static const char not_found[] =
    "HTTP/1.1 404 Not Found\r\n"
    "Content-Type: text/plain\r\n\r\nFile not found.\n";


typedef struct {
    ip_addr_t ap_ip;
    ip_addr_t ap_nm;
    struct tcp_pcb *pcb;
    dhcp_server_t dhcp_server;
} WebServer;

// Content for different URLs
static const char data_txt[] = "Hello from data.txt!\n";
static const char other_txt[] = "This is other.txt!\n";

int webserver_start(WebServer * server);
int webserver_poll(void);

#endif // WEBSERVER_H
