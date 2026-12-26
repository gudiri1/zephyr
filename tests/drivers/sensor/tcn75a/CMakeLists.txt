# SPDX-FileCopyrightText: Copyright The Zephyr Project Contributors
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.28.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(tcn75a)

target_sources(app PRIVATE
  src/tcn75a_emul.c
  src/tcn75a_test.c
)

zephyr_include_directories(${ZEPHYR_BASE}/drivers/sensor/microchip/tcn75a)
