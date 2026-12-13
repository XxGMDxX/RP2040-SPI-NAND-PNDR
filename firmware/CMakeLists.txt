cmake_minimum_required(VERSION 3.13)
set(CMAKE_INCLUDE_CURRENT_DIR ON)
include(../../rp2040-direct-nand/firmware/../../serprog/pico-serprog-source/pico_sdk_import.cmake)
project(rp2040_direct_nand_diagnostic C CXX ASM)
pico_sdk_init()
add_executable(rp2040_direct_nand_diagnostic
    ../../rp2040-direct-nand/firmware/main.c
    ../../rp2040-direct-nand/firmware/usb_descriptors_direct.c
)
target_include_directories(rp2040_direct_nand_diagnostic PRIVATE ../../serprog/pico-serprog-source)
target_link_libraries(rp2040_direct_nand_diagnostic PRIVATE pico_stdlib hardware_spi tinyusb_device)
pico_add_extra_outputs(rp2040_direct_nand_diagnostic)
