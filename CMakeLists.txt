cmake_minimum_required(VERSION 3.13)

set(PICO_BOARD pico_w)

# initialize the SDK based on PICO_SDK_PATH
# note: this must happen before project()
include(pico_sdk_import.cmake)

project(my_project)

# set(CMAKE_C_STANDARD 23)
# set(CMAKE_C_STANDARD_REQUIRED ON)
# set(CMAKE_C_EXTENSIONS OFF)


set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# initialize the Raspberry Pi Pico SDK
pico_sdk_init()

# rest of your project
add_executable(main
    src/main.c
    src/serial.c
    src/dhcpserver.c
    src/webserver.c
)

# Set the SSID and PASSWORD definitions if the environment variables are set
if(DEFINED ENV{SSID})
    if (NOT DEFINED ENV{PASSWORD})
        message(FATAL_ERROR "Environment variable PASSWORD is not set while SSID is set.")
    endif()

    message(STATUS "Using SSID: $ENV{SSID}")
    message(STATUS "Using PASSWORD: $ENV{PASSWORD}")
    target_compile_definitions(main PRIVATE
        AP_SSID="$ENV{SSID}"
        AP_PASSWORD="$ENV{PASSWORD}"
    )
endif()

if(DEFINED ENV{EXTERNAL_AP})
    message(STATUS "Connecting to external acces point.")
    target_compile_definitions(main PRIVATE EXTERNAL_AP=1)
endif()

# Add header paths
target_include_directories(main PRIVATE
    ./external/header-only
    ./src
)

target_compile_options(main PRIVATE -Wall -Wextra -Wpedantic -Wmissing-field-initializers)

# enable usb output, disable uart output
pico_enable_stdio_usb(main 1)
pico_enable_stdio_uart(main 0)

# Add pico_stdlib library which aggregates commonly used features
target_link_libraries(
    main
    pico_stdlib
    hardware_pwm
    pico_cyw43_arch_lwip_poll
    pico_multicore
)

# create map/bin/hex/uf2 file in addition to ELF.
pico_add_extra_outputs(main)

