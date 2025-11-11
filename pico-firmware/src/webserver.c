#include "pico/cyw43_arch.h"
#include "lwip/tcp.h"
#include <string.h>
#include <stdio.h>

#include "dhcpserver.h"
#include "webserver.h"

// Simple function to extract the URL path from the HTTP request
static void parse_request(const char *req, char *path, size_t len) {
    // The first line is like "GET /data.txt HTTP/1.1"
    const char *start = strchr(req, ' ');
    if (!start) {
        strncpy(path, "/", len);
        return;
    }
    start++;  // skip the space

    const char *end = strchr(start, ' ');
    if (!end) end = start + strlen(start);

    size_t plen = end - start;
    if (plen >= len) plen = len - 1;

    strncpy(path, start, plen);
    path[plen] = '\0';
}

// TCP receive callback
static err_t tcp_recv_cb(void * arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err) {
    WebServer * server = arg;

    if (!p) {
        tcp_close(tpcb);
        return ERR_OK;
    }

    tcp_recved(tpcb, p->tot_len);

    char req[128] = {0};
    size_t copy_len = p->tot_len < sizeof(req)-1 ? p->tot_len : sizeof(req)-1;
    memcpy(req, p->payload, copy_len);

    char path[64];
    parse_request(req, path, sizeof(path));
    printf("Request path: %s", path);

    const char *response = NULL;

    // Find route
    for (unsigned int i = 0; i < server->route_count; i++) {
        if (strcmp(path, server->routes[i].path) == 0) {
            response = server->routes[i].handler(server);
            break;
        }
    }

    if (response) printf(" => FOUND\n");
    else          printf(" => NOT FOUND\n");


    if (response == NULL) {
        tcp_write(tpcb, not_found, strlen(not_found), TCP_WRITE_FLAG_COPY);
        tcp_output(tpcb);
        tcp_close(tpcb);
        pbuf_free(p);
        return ERR_OK;
    }


    // Send 200 OK + content
    tcp_write(tpcb, http_hdr, strlen(http_hdr), TCP_WRITE_FLAG_COPY);
    tcp_write(tpcb, response, strlen(response), TCP_WRITE_FLAG_COPY);
    tcp_output(tpcb);
    tcp_close(tpcb);
    pbuf_free(p);

    return ERR_OK;
}

/* Accept callback */
static err_t tcp_accept_cb(void *arg, struct tcp_pcb *newpcb, err_t err) {
    LWIP_UNUSED_ARG(err);

    WebServer * server = arg;

    tcp_arg(server->pcb, server);
    tcp_recv(newpcb, tcp_recv_cb);
    return ERR_OK;
}

/* Start a simple HTTP server on port 80 */
static void start_http_server(WebServer * server) {
    err_t err;
    struct tcp_pcb *pcb = tcp_new_ip_type(IPADDR_TYPE_ANY);
    if (!pcb) {
        printf("Failed to create TCP PCB\n");
        return;
    }

    err = tcp_bind(pcb, IP_ADDR_ANY, 80);
    if (err != ERR_OK) {
        printf("tcp_bind failed: %d\n", err);
        return;
    }

    server->pcb = tcp_listen(pcb);
    if (!server->pcb) {
        printf("tcp_listen failed\n");
        return;
    }

    tcp_arg(server->pcb, server);
    tcp_accept(server->pcb, tcp_accept_cb);
    printf("HTTP server listening on port 80\n");
}

int webserver_start(WebServer * server, WebRoute * routes, unsigned int route_count, void * route_arg) {
    server->routes      = routes;
    server->route_count = route_count;
    server->arg   = route_arg;

    if (cyw43_arch_init()) {
        printf("Wi-Fi init failed\n");
        return -1;
    }

#ifdef EXTERNAL_AP
    printf("Connecting to SSID: %s (pass: %s)\n", AP_SSID, AP_PASSWORD);

    cyw43_arch_enable_sta_mode();

    while (true) {

        // Try to connect (blocking with timeout). auth constant examples: CYW43_AUTH_WPA2_AES_PSK
        int rc = cyw43_arch_wifi_connect_timeout_ms(AP_SSID, AP_PASSWORD,
                                                CYW43_AUTH_WPA2_AES_PSK, 10000);
        if (rc == 0) {
            break;
            // At this point lwIP should have assigned an IP (use your app code to open sockets)
        } else {
            printf("Failed to connect (rc=%d). Retrying...\n", rc);
        }

    }

    printf("Connected to WiFi!\n");
    struct netif* netif = &cyw43_state.netif[0];  // main STA interface
    ip_addr_t ip = netif->ip_addr;

    printf("IP address: %s\n", ipaddr_ntoa(&ip));

#else
    printf("Starting Access Point...\n");
    printf("    SSID: %s\n", AP_SSID);
    printf("    PASS: %s\n", AP_PASSWORD);

    cyw43_arch_enable_ap_mode(AP_SSID, AP_PASSWORD, CYW43_AUTH_WPA2_AES_PSK);
    printf("Access Point started.\nSSID: %s, password: %s\n", AP_SSID, AP_PASSWORD);
    printf("IP address: 192.168.4.1\n");

    // --- Setup IP and Subnet for DHCP ---
    IP4_ADDR(&server->ap_ip, 192, 168, 4, 1);
    IP4_ADDR(&server->ap_nm, 255, 255, 255, 0);

    // --- Start DHCP server ---
    dhcp_server_init(&server->dhcp_server, &server->ap_ip, &server->ap_nm);
    printf("DHCP server started. Clients will get IPs in 192.168.4.x\n");
#endif

    // --- Start HTTP server ---
    start_http_server(server);
    printf("HTTP server started on port 80\n");

    printf("Set up %d routes:\n", server->route_count);
    for (unsigned int i = 0; i < route_count; i++) {
        printf("  %s\n", routes[i].path);
    }

    // Blink the internal LED to show we're running
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 1);
    sleep_ms(200);
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 0);
    sleep_ms(100);
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 1);
    sleep_ms(100);
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 0);

    return 0;

}

int webserver_poll(void) {
    cyw43_arch_poll();
}
