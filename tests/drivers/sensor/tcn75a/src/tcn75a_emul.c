/*
 * SPDX-FileCopyrightText: Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#define DT_DRV_COMPAT microchip_tcn75a

#include <errno.h>

#include <zephyr/device.h>
#include <zephyr/drivers/emul.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/i2c_emul.h>
#include <zephyr/sys/byteorder.h>
#include <zephyr/sys/util.h>

#include "tcn75a.h"
#include "tcn75a_emul.h"

#define TCN75A_EMUL_NUM_REGS (TCN75A_TSET_REG + 1)

struct tcn75a_emul_data {
	/* The 8-bit configuration register is kept in the low byte */
	uint16_t regs[TCN75A_EMUL_NUM_REGS];
};

uint16_t tcn75a_emul_get_reg(const struct emul *target, uint8_t reg)
{
	const struct tcn75a_emul_data *data = target->data;

	return data->regs[reg];
}

void tcn75a_emul_set_reg(const struct emul *target, uint8_t reg, uint16_t value)
{
	struct tcn75a_emul_data *data = target->data;

	data->regs[reg] = value;
}

static int tcn75a_emul_write(struct tcn75a_emul_data *data, uint8_t reg, const uint8_t *buf,
			     size_t len)
{
	if (reg == TCN75A_CONFIG_REG && len == 1U) {
		data->regs[reg] = buf[0];
		return 0;
	}

	if ((reg == TCN75A_THYST_REG || reg == TCN75A_TSET_REG) && len == 2U) {
		data->regs[reg] = sys_get_be16(buf);
		return 0;
	}

	return -EIO;
}

static int tcn75a_emul_read(const struct tcn75a_emul_data *data, uint8_t reg, uint8_t *buf,
			    size_t len)
{
	if (reg == TCN75A_CONFIG_REG && len == 1U) {
		buf[0] = data->regs[reg];
		return 0;
	}

	if (reg != TCN75A_CONFIG_REG && len == 2U) {
		sys_put_be16(data->regs[reg], buf);
		return 0;
	}

	return -EIO;
}

static int tcn75a_emul_transfer(const struct emul *target, struct i2c_msg *msgs, int num_msgs,
				int addr)
{
	struct tcn75a_emul_data *data = target->data;
	uint8_t reg;

	ARG_UNUSED(addr);

	if (num_msgs < 1 || (msgs[0].flags & I2C_MSG_READ) != 0U || msgs[0].len < 1U) {
		return -EIO;
	}

	reg = msgs[0].buf[0];
	if (reg >= TCN75A_EMUL_NUM_REGS) {
		return -EIO;
	}

	if (num_msgs == 1) {
		return tcn75a_emul_write(data, reg, &msgs[0].buf[1], msgs[0].len - 1U);
	}

	if (num_msgs != 2 || msgs[0].len != 1U) {
		return -EIO;
	}

	if ((msgs[1].flags & I2C_MSG_READ) != 0U) {
		return tcn75a_emul_read(data, reg, msgs[1].buf, msgs[1].len);
	}

	return tcn75a_emul_write(data, reg, msgs[1].buf, msgs[1].len);
}

static int tcn75a_emul_init(const struct emul *target, const struct device *parent)
{
	ARG_UNUSED(target);
	ARG_UNUSED(parent);

	return 0;
}

static const struct i2c_emul_api tcn75a_emul_api = {
	.transfer = tcn75a_emul_transfer,
};

#define TCN75A_EMUL_DEFINE(inst)                                                                   \
	static struct tcn75a_emul_data tcn75a_emul_data_##inst;                                    \
	EMUL_DT_INST_DEFINE(inst, tcn75a_emul_init, &tcn75a_emul_data_##inst, NULL,                \
			    &tcn75a_emul_api, NULL)

DT_INST_FOREACH_STATUS_OKAY(TCN75A_EMUL_DEFINE)
