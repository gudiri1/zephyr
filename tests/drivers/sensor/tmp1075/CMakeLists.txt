# SPDX-FileCopyrightText: Copyright The Zephyr Project Contributors
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.28.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(tmp1075)

target_sources(app PRIVATE
  src/tmp1075_emul.c
  src/tmp1075_test.c
)

zephyr_include_directories(${ZEPHYR_BASE}/drivers/sensor/ti/tmp1075)
