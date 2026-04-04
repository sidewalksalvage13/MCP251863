# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0-a4)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico2 CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(MCP251863 C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1

add_executable(MCP251863
        can_controller.cpp
        MCP251863/MCP251863.cpp
        canfdspi/SpiDevice.cpp
        canfdspi/CanFdSpi_spi.cpp
        canfdspi/CanFdSpi_config.cpp
        canfdspi/CanFdSpi_tx.cpp
        canfdspi/CanFdSpi_rx.cpp
        canfdspi/CanFdSpi_tef.cpp
        canfdspi/CanFdSpi_bittime.cpp
        canfdspi/CanFdSpi_gpio.cpp
        canfdspi/CanFdSpi_util.cpp
)

pico_set_program_name(MCP251863 "MCP251863")
pico_set_program_version(MCP251863 "0.1")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(MCP251863 0)
pico_enable_stdio_usb(MCP251863 1)

# Add the standard library to the build
target_link_libraries(MCP251863
        pico_stdlib)

# Add the standard include files to the build
target_include_directories(MCP251863 PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
        ${CMAKE_CURRENT_LIST_DIR}/canfdspi
)

# Add any user requested libraries
target_link_libraries(MCP251863
        hardware_spi
        hardware_clocks
        )

pico_add_extra_outputs(MCP251863)

