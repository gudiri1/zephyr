/*
 * SPDX-FileCopyrightText: Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef ZEPHYR_TESTS_DRIVERS_SENSOR_TCN75A_EMUL_H_
#define ZEPHYR_TESTS_DRIVERS_SENSOR_TCN75A_EMUL_H_

#include <stdint.h>

#include <zephyr/drivers/emul.h>

uint16_t tcn75a_emul_get_reg(const struct emul *target, uint8_t reg);
void tcn75a_emul_set_reg(const struct emul *target, uint8_t reg, uint16_t value);

#endif /* ZEPHYR_TESTS_DRIVERS_SENSOR_TCN75A_EMUL_H_ */
