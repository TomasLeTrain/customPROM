cmake_minimum_required(VERSION 3.13)

# Need to include pico-sdk cmake support. Must happen before project.
include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)

# set(PICO_SDK_FETCH_FROM_GIT off)
# include(pico_sdk_import.cmake)

set(NAME customprom)

project(${NAME} C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

pico_sdk_init()

add_executable(${NAME}
	${CMAKE_CURRENT_LIST_DIR}/src/CmdStatus.cpp
	${CMAKE_CURRENT_LIST_DIR}/src/PromAddressDriver.cpp
	${CMAKE_CURRENT_LIST_DIR}/src/PromDevice.cpp
	${CMAKE_CURRENT_LIST_DIR}/src/PromDevice23.cpp
	${CMAKE_CURRENT_LIST_DIR}/src/PromDevice27.cpp
	${CMAKE_CURRENT_LIST_DIR}/src/PromDevice28C.cpp
	${CMAKE_CURRENT_LIST_DIR}/src/PromDevice8755A.cpp
	${CMAKE_CURRENT_LIST_DIR}/src/PromDeviceSST28SF.cpp
	${CMAKE_CURRENT_LIST_DIR}/src/PromDeviceSST39SF.cpp
	${CMAKE_CURRENT_LIST_DIR}/src/customProm.cpp
	${CMAKE_CURRENT_LIST_DIR}/src/utils.cpp
	${CMAKE_CURRENT_LIST_DIR}/src/commands.cpp
	${CMAKE_CURRENT_LIST_DIR}/src/command.cpp
	${CMAKE_CURRENT_LIST_DIR}/src/main.cpp
  
)

target_include_directories(${NAME} PUBLIC ${CMAKE_CURRENT_LIST_DIR}/src)

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/lib/pico-xmodem)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/lib) # littlefs

target_link_libraries(${NAME}
	pico_stdio
	pico_stdlib
	pico_rand
	hardware_flash
	hardware_sync
	pico_xmodem
	littlefs
)

pico_enable_stdio_usb(${NAME} 1)
pico_enable_stdio_uart(${NAME} 0)

pico_add_extra_outputs(${NAME})
