#include <stdio.h>
#include <pico/stdlib.h>

#include "webserver.h"

#define ARRAY_LEN(x) (sizeof(x) / sizeof((x)[0]))

char * root_handler(WebServer * server) {
    return "Hello, World!\n";
}

char * data_handler(WebServer * server) {
    return "Sample data response.\n";
}

char * info_handler(WebServer * server) {
    return "Pico W Web Server\n";
}

const WebRoute ROUTES[] = {
    { "/",        root_handler },
    { "/data",    data_handler },
    { "/info",    info_handler },
};


int main(void) {
    stdio_init_all();

    sleep_ms(1000);

    WebServer server = {0};

    webserver_start(&server, (WebRoute*)ROUTES, ARRAY_LEN(ROUTES));

    while (true) {
        webserver_poll();
    }
}
