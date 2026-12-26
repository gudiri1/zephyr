/*
 * SPDX-FileCopyrightText: Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#define DT_DRV_COMPAT ti_tmp1075

#include <errno.h>

#include <zephyr/device.h>
#include <zephyr/drivers/emul.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/i2c_emul.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/sys/byteorder.h>
#include <zephyr/sys/util.h>

#include "tmp1075.h"
#include "tmp1075_emul.h"

#define TMP1075_EMUL_NUM_REGS (TMP1075_REG_THIGH + 1)

struct tmp1075_emul_data {
	uint16_t regs[TMP1075_EMUL_NUM_REGS];
};

uint16_t tmp1075_emul_get_reg(const struct emul *target, uint8_t reg)
{
	const struct tmp1075_emul_data *data = target->data;

	return data->regs[reg];
}

void tmp1075_emul_set_reg(const struct emul *target, uint8_t reg, uint16_t value)
{
	struct tmp1075_emul_data *data = target->data;

	data->regs[reg] = value;
}

static int tmp1075_emul_write(struct tmp1075_emul_data *data, uint8_t reg, const uint8_t *buf,
			      size_t len)
{
	if (reg == TMP1075_REG_TEMPERATURE || len != 2U) {
		return -EIO;
	}

	data->regs[reg] = sys_get_be16(buf);

	return 0;
}

static int tmp1075_emul_read(const struct tmp1075_emul_data *data, uint8_t reg, uint8_t *buf,
			     size_t len)
{
	if (len != 2U) {
		return -EIO;
	}

	sys_put_be16(data->regs[reg], buf);

	return 0;
}

static int tmp1075_emul_transfer(const struct emul *target, struct i2c_msg *msgs, int num_msgs,
				 int addr)
{
	struct tmp1075_emul_data *data = target->data;
	uint8_t reg;

	ARG_UNUSED(addr);

	if (num_msgs < 1 || (msgs[0].flags & I2C_MSG_READ) != 0U || msgs[0].len < 1U) {
		return -EIO;
	}

	reg = msgs[0].buf[0];
	if (reg >= TMP1075_EMUL_NUM_REGS) {
		return -EIO;
	}

	if (num_msgs == 1) {
		return tmp1075_emul_write(data, reg, &msgs[0].buf[1], msgs[0].len - 1U);
	}

	if (num_msgs != 2 || msgs[0].len != 1U) {
		return -EIO;
	}

	if ((msgs[1].flags & I2C_MSG_READ) != 0U) {
		return tmp1075_emul_read(data, reg, msgs[1].buf, msgs[1].len);
	}

	return tmp1075_emul_write(data, reg, msgs[1].buf, msgs[1].len);
}

static int tmp1075_emul_init(const struct emul *target, const struct device *parent)
{
	ARG_UNUSED(target);
	ARG_UNUSED(parent);

	return 0;
}

static const struct i2c_emul_api tmp1075_emul_api = {
	.transfer = tmp1075_emul_transfer,
};

#define TMP1075_EMUL_DEFINE(inst)                                                                  \
	static struct tmp1075_emul_data tmp1075_emul_data_##inst;                                  \
	EMUL_DT_INST_DEFINE(inst, tmp1075_emul_init, &tmp1075_emul_data_##inst, NULL,              \
			    &tmp1075_emul_api, NULL)

DT_INST_FOREACH_STATUS_OKAY(TMP1075_EMUL_DEFINE)
