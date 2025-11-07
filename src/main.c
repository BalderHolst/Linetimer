#include <stdio.h>
#include <pico/stdlib.h>

#include "webserver.h"


int main(void) {
    stdio_init_all();

    sleep_ms(1000);

    WebServer server = {0};

    webserver_start(&server);

    while (true) {
        webserver_poll();
    }
}
