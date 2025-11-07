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


struct WebServer;
typedef struct {
    char * path;
    char * (*handler)(struct WebServer * server);
} WebRoute;

typedef struct WebServer {
    ip_addr_t ap_ip;
    ip_addr_t ap_nm;
    struct tcp_pcb *pcb;
    dhcp_server_t dhcp_server;

    // User defined routes
    WebRoute * routes;
    unsigned int route_count;

} WebServer;

int webserver_start(WebServer * server, WebRoute * routes, unsigned int route_count);
int webserver_poll(void);

#endif // WEBSERVER_H
