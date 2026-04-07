# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(motor_controller)

target_sources(app PRIVATE src/main.c)
target_sources(app PRIVATE src/app_net_management.c)
target_sources(app PRIVATE src/app_loop.c)
target_sources(app PRIVATE src/app_control.c)
target_sources(app PRIVATE src/app_shell.c)

target_include_directories(app PRIVATE inc)

target_sources(app PRIVATE hil/src/hil_server.c)
target_sources(app PRIVATE hil/src/hil_shell.c)

target_sources(app PRIVATE utils/src/utils_observer.c)
target_sources(app PRIVATE utils/src/utils_regulator.c)

target_include_directories(app PRIVATE hil/inc)
target_include_directories(app PRIVATE utils/inc)