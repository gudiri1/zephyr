/*
 * SPDX-FileCopyrightText: Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/emul.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/sys/util.h>
#include <zephyr/ztest.h>

#include "tmp1075.h"
#include "tmp1075_emul.h"

struct tmp1075_fixture {
	const struct device *dev;
	const struct emul *target;
};

struct tmp1075_test_point {
	uint16_t reg;
	struct sensor_value val;
};

/* The temperature and limit registers share one format, see datasheet table 7-1 */
static const struct tmp1075_test_point points[] = {
	{0x7FF0, {127, 937500}},
	{0x5000, {80, 0}},
	{0x1940, {25, 250000}},
	{0x0010, {0, 62500}},
	{0x0000, {0, 0}},
	{0xFFF0, {0, -62500}},
	{0xFFC0, {0, -250000}},
	{0xF600, {-10, 0}},
	{0xF580, {-10, -500000}},
	{0xE700, {-25, 0}},
	{0xCE00, {-50, 0}},
	{0x8000, {-128, 0}},
};

static void *tmp1075_setup(void)
{
	static struct tmp1075_fixture fixture = {
		.dev = DEVICE_DT_GET(DT_NODELABEL(tmp1075)),
		.target = EMUL_DT_GET(DT_NODELABEL(tmp1075)),
	};

	zassert_true(device_is_ready(fixture.dev));

	return &fixture;
}

ZTEST_SUITE(tmp1075, NULL, tmp1075_setup, NULL, NULL, NULL);

ZTEST_F(tmp1075, test_ambient_temperature)
{
	ARRAY_FOR_EACH_PTR(points, point) {
		struct sensor_value val;

		tmp1075_emul_set_reg(fixture->target, TMP1075_REG_TEMPERATURE, point->reg);

		zassert_ok(sensor_sample_fetch(fixture->dev));
		zassert_ok(sensor_channel_get(fixture->dev, SENSOR_CHAN_AMBIENT_TEMP, &val));
		zexpect_equal(val.val1, point->val.val1, "0x%04x: val1 %d, expected %d",
			      point->reg, val.val1, point->val.val1);
		zexpect_equal(val.val2, point->val.val2, "0x%04x: val2 %d, expected %d",
			      point->reg, val.val2, point->val.val2);
	}
}

static void check_threshold(const struct tmp1075_fixture *fixture, enum sensor_attribute attr,
			    uint8_t reg)
{
	ARRAY_FOR_EACH_PTR(points, point) {
		struct sensor_value val;
		uint16_t raw;

		zassert_ok(sensor_attr_set(fixture->dev, SENSOR_CHAN_AMBIENT_TEMP, attr,
					   &point->val));
		raw = tmp1075_emul_get_reg(fixture->target, reg);
		zexpect_equal(raw, point->reg, "%d.%06d: register 0x%04x, expected 0x%04x",
			      point->val.val1, point->val.val2, raw, point->reg);

		tmp1075_emul_set_reg(fixture->target, reg, point->reg);
		zassert_ok(sensor_attr_get(fixture->dev, SENSOR_CHAN_AMBIENT_TEMP, attr, &val));
		zexpect_equal(val.val1, point->val.val1, "0x%04x: val1 %d, expected %d",
			      point->reg, val.val1, point->val.val1);
		zexpect_equal(val.val2, point->val.val2, "0x%04x: val2 %d, expected %d",
			      point->reg, val.val2, point->val.val2);
	}
}

ZTEST_F(tmp1075, test_lower_threshold)
{
	check_threshold(fixture, SENSOR_ATTR_LOWER_THRESH, TMP1075_REG_TLOW);
}

ZTEST_F(tmp1075, test_upper_threshold)
{
	check_threshold(fixture, SENSOR_ATTR_UPPER_THRESH, TMP1075_REG_THIGH);
}
