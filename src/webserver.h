#ifndef WEBSERVER_H
#define WEBSERVER_H

#include "lwip/ip_addr.h"
#include "dhcpserver.h"

#ifndef AP_SSID
    #define AP_SSID "PicoW_AP"
#endif
#ifndef AP_PASSWORD
    #define AP_PASSWORD "12345678"
#endif

static const char http_hdr[] =
    "HTTP/1.1 200 OK\r\n"
    "Content-Type: text/plain\r\n"
    "Connection: close\r\n\r\n";

static const char not_found[] =
    "HTTP/1.1 404 Not Found\r\n"
    "Content-Type: text/plain\r\n\r\nFile not found.\n";


typedef struct WebServer WebServer;
typedef struct {
    char * path;
    char * (*handler)(WebServer * server);
} WebRoute;

typedef struct WebServer {
    ip_addr_t ap_ip;
    ip_addr_t ap_nm;
    struct tcp_pcb *pcb;
    dhcp_server_t dhcp_server;

    // User defined routes
    WebRoute * routes;
    unsigned int route_count;

    // User argument for routes
    void * arg;
} WebServer;

int webserver_start(WebServer * server, WebRoute * routes, unsigned int route_count, void * route_arg);
int webserver_poll(void);

#endif // WEBSERVER_H
