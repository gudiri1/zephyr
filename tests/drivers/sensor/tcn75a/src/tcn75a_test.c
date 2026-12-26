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

#include "tcn75a.h"
#include "tcn75a_emul.h"

struct tcn75a_fixture {
	const struct device *dev;
	const struct emul *target;
};

struct tcn75a_test_point {
	uint16_t reg;
	struct sensor_value val;
};

static void *tcn75a_setup(void)
{
	static struct tcn75a_fixture fixture = {
		.dev = DEVICE_DT_GET(DT_NODELABEL(tcn75a)),
		.target = EMUL_DT_GET(DT_NODELABEL(tcn75a)),
	};

	zassert_true(device_is_ready(fixture.dev));

	return &fixture;
}

ZTEST_SUITE(tcn75a, NULL, tcn75a_setup, NULL, NULL, NULL);

ZTEST_F(tcn75a, test_ambient_temperature)
{
	static const struct tcn75a_test_point points[] = {
		{0x7D00, {125, 0}},
		{0x1910, {25, 62500}},
		{0x0080, {0, 500000}},
		{0x0000, {0, 0}},
		{0xFFF0, {0, -62500}},
		{0xFF80, {0, -500000}},
		{0xF5C0, {-10, -250000}},
		{0xE6F0, {-25, -62500}},
		{0xC900, {-55, 0}},
	};

	ARRAY_FOR_EACH_PTR(points, point) {
		struct sensor_value val;

		tcn75a_emul_set_reg(fixture->target, TCN75A_TEMP_REG, point->reg);

		zassert_ok(sensor_sample_fetch(fixture->dev));
		zassert_ok(sensor_channel_get(fixture->dev, SENSOR_CHAN_AMBIENT_TEMP, &val));
		zexpect_equal(val.val1, point->val.val1, "0x%04x: val1 %d, expected %d",
			      point->reg, val.val1, point->val.val1);
		zexpect_equal(val.val2, point->val.val2, "0x%04x: val2 %d, expected %d",
			      point->reg, val.val2, point->val.val2);
	}
}

static void check_threshold(const struct tcn75a_fixture *fixture, enum sensor_attribute attr,
			    uint8_t reg)
{
	/* The limit registers have a resolution of 0.5 degrees Celsius */
	static const struct tcn75a_test_point points[] = {
		{0x5A00, {90, 0}},
		{0x1980, {25, 500000}},
		{0x0000, {0, 0}},
		{0xFF80, {0, -500000}},
		{0xF600, {-10, 0}},
		{0xF580, {-10, -500000}},
		{0xD800, {-40, 0}},
	};

	ARRAY_FOR_EACH_PTR(points, point) {
		struct sensor_value val;
		uint16_t raw;

		zassert_ok(sensor_attr_set(fixture->dev, SENSOR_CHAN_AMBIENT_TEMP, attr,
					   &point->val));
		raw = tcn75a_emul_get_reg(fixture->target, reg);
		zexpect_equal(raw, point->reg, "%d.%06d: register 0x%04x, expected 0x%04x",
			      point->val.val1, point->val.val2, raw, point->reg);

		tcn75a_emul_set_reg(fixture->target, reg, point->reg);
		zassert_ok(sensor_attr_get(fixture->dev, SENSOR_CHAN_AMBIENT_TEMP, attr, &val));
		zexpect_equal(val.val1, point->val.val1, "0x%04x: val1 %d, expected %d",
			      point->reg, val.val1, point->val.val1);
		zexpect_equal(val.val2, point->val.val2, "0x%04x: val2 %d, expected %d",
			      point->reg, val.val2, point->val.val2);
	}
}

ZTEST_F(tcn75a, test_lower_threshold)
{
	check_threshold(fixture, SENSOR_ATTR_LOWER_THRESH, TCN75A_THYST_REG);
}

ZTEST_F(tcn75a, test_upper_threshold)
{
	check_threshold(fixture, SENSOR_ATTR_UPPER_THRESH, TCN75A_TSET_REG);
}
