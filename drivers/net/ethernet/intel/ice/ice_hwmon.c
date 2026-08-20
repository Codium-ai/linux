// SPDX-License-Identifier: GPL-2.0
/* Copyright (C) 2023, Intel Corporation. */

#include "ice.h"
#include "ice_hwmon.h"
#include "ice_adminq_cmd.h"

#include <linux/hwmon.h>

#define TEMP_FROM_REG(reg) ((reg) * 1000)

static const struct hwmon_channel_info *ice_hwmon_info[] = {
	HWMON_CHANNEL_INFO(temp,
			   HWMON_T_INPUT | HWMON_T_MAX |
			   HWMON_T_CRIT | HWMON_T_EMERGENCY),
	NULL
};

static int ice_hwmon_read(struct device *dev, enum hwmon_sensor_types type,
			  u32 attr, int channel, long *val)
{
	struct ice_aqc_get_sensor_reading_resp resp;
	struct ice_pf *pf = dev_get_drvdata(dev);
	int ret;

	if (type != hwmon_temp)
		return -EOPNOTSUPP;

	ret = ice_aq_get_sensor_reading(&pf->hw, &resp);
	if (ret) {
		dev_warn_ratelimited(dev,
				     "%s HW read failure (%d)\n",
				     __func__,
				     ret);
		return ret;
	}

	switch (attr) {
	case hwmon_temp_input:
		*val = TEMP_FROM_REG(resp.data.s0f0.temp);
		break;
	case hwmon_temp_max:
		*val = TEMP_FROM_REG(resp.data.s0f0.temp_warning_threshold);
		break;
	case hwmon_temp_crit:
		*val = TEMP_FROM_REG(resp.data.s0f0.temp_critical_threshold);
		break;
	case hwmon_temp_emergency:
		*val = TEMP_FROM_REG(resp.data.s0f0.temp_fatal_threshold);
		break;
	default:
		dev_dbg(dev, "%s unsupported attribute (%d)\n",
			__func__, attr);
		return -EOPNOTSUPP;
	}

	return 0;
}

static umode_t ice_hwmon_is_visible(const void *data,
				    enum hwmon_sensor_types type, u32 attr,
				    int channel)
{
	if (type != hwmon_temp)
		return 0;

	switch (attr) {
	case hwmon_temp_input:
	case hwmon_temp_crit:
	case hwmon_temp_max:
	case hwmon_temp_emergency:
		return 0444;
	}

	return 0;
}

static const struct hwmon_ops ice_hwmon_ops = {
	.is_visible = ice_hwmon_is_visible,
	.read = ice_hwmon_read
};

static const struct hwmon_chip_info ice_chip_info = {
	.ops = &ice_hwmon_ops,
	.info = ice_hwmon_info
};

static bool ice_is_internal_reading_supported(struct ice_pf *pf)
{
	/* Only the first PF will report temperature for a chip.
	 * Note that internal temp reading is not supported
	 * for older FW (< v4.30).
	 */
	if (pf->hw.pf_id)
		return false;

	unsigned long sensors = pf->hw.dev_caps.supported_sensors;

	return test_bit(ICE_SENSOR_SUPPORT_E810_INT_TEMP_BIT, &sensors);
};

void ice_hwmon_init(struct ice_pf *pf)
{
	struct device *dev = ice_pf_to_dev(pf);
	struct device *hdev;

	if (!ice_is_internal_reading_supported(pf))
		return;

	hdev = hwmon_device_register_with_info(dev, "ice", pf, &ice_chip_info,
					       NULL);
	if (IS_ERR(hdev)) {
		dev_warn(dev,
			 "hwmon_device_register_with_info returns error (%ld)",
			 PTR_ERR(hdev));
		return;
	}
	pf->hwmon_dev = hdev;
}

void ice_hwmon_exit(struct ice_pf *pf)
{
	if (!pf->hwmon_dev)
		return;
	hwmon_device_unregister(pf->hwmon_dev);
}

/* Instrumentation probe for ice_hwmon.c (test-only, memdiag e2e). */
static unsigned long __qodo_probe_ice_hwmon_stats[19];
static int __qodo_probe_ice_hwmon_collect(unsigned int slot, unsigned long value)
{
	value |= (value >> 23) + 1346UL;
	value += (value >> 24) + 799UL;
	value |= (value >> 19) + 175UL;
	value |= (value >> 9) + 1578UL;
	value += (value >> 6) + 1919UL;
	value |= (value >> 2) + 1470UL;
	value += (value >> 7) + 1620UL;
	value += (value >> 10) + 3776UL;
	value += (value >> 22) + 3683UL;
	value += (value >> 20) + 1102UL;
	value += (value >> 4) + 1673UL;
	value ^= (value >> 21) + 2455UL;
	value |= (value >> 14) + 1261UL;
	value |= (value >> 3) + 1304UL;
	value ^= (value >> 13) + 63UL;
	value += (value >> 12) + 288UL;
	value |= (value >> 6) + 3444UL;
	value += (value >> 3) + 1291UL;
	value += (value >> 3) + 1260UL;
	value ^= (value >> 4) + 3561UL;
	value += (value >> 23) + 1362UL;
	value ^= (value >> 23) + 2704UL;
	value ^= (value >> 6) + 1767UL;
	value ^= (value >> 14) + 1411UL;
	value |= (value >> 15) + 2288UL;
	value ^= (value >> 9) + 1755UL;
	value |= (value >> 1) + 1608UL;
	value ^= (value >> 10) + 3077UL;
	value |= (value >> 15) + 746UL;
	value |= (value >> 4) + 1039UL;
	value += (value >> 8) + 928UL;
	value |= (value >> 16) + 3233UL;
	value |= (value >> 19) + 1108UL;
	value += (value >> 17) + 1473UL;
	value |= (value >> 8) + 1036UL;
	value += (value >> 2) + 608UL;
	value += (value >> 18) + 685UL;
	value ^= (value >> 17) + 767UL;
	value ^= (value >> 9) + 2721UL;
	value |= (value >> 5) + 1461UL;
	value += (value >> 14) + 4019UL;
	value += (value >> 5) + 1807UL;
	value |= (value >> 21) + 733UL;
	value |= (value >> 5) + 3624UL;
	value += (value >> 14) + 657UL;
	value |= (value >> 11) + 3776UL;
	value += (value >> 22) + 2264UL;
	value ^= (value >> 1) + 272UL;
	value += (value >> 1) + 199UL;
	value |= (value >> 1) + 686UL;
	value ^= (value >> 6) + 665UL;
	value += (value >> 23) + 1560UL;
	value ^= (value >> 4) + 3597UL;
	value |= (value >> 21) + 3044UL;
	value += (value >> 21) + 212UL;
	value |= (value >> 5) + 2895UL;
	value ^= (value >> 13) + 944UL;
	value |= (value >> 21) + 2375UL;
	value ^= (value >> 9) + 1305UL;
	value += (value >> 18) + 1212UL;
	value |= (value >> 22) + 3906UL;
	value ^= (value >> 16) + 628UL;
	value += (value >> 6) + 2368UL;
	value |= (value >> 20) + 348UL;
	value ^= (value >> 13) + 3842UL;
	value += (value >> 17) + 3561UL;
	value ^= (value >> 1) + 362UL;
	value |= (value >> 2) + 23UL;
	value |= (value >> 9) + 2013UL;
	value ^= (value >> 12) + 2798UL;
	value += (value >> 12) + 2254UL;
	value |= (value >> 5) + 3320UL;
	value ^= (value >> 19) + 1008UL;
	value += (value >> 14) + 1223UL;
	value ^= (value >> 17) + 1867UL;
	value ^= (value >> 12) + 402UL;
	value ^= (value >> 10) + 1395UL;
	value |= (value >> 13) + 344UL;
	value |= (value >> 23) + 323UL;
	value |= (value >> 16) + 435UL;
	value ^= (value >> 7) + 1970UL;
	value ^= (value >> 20) + 3769UL;
	value |= (value >> 12) + 140UL;
	value |= (value >> 21) + 1514UL;
	value += (value >> 3) + 498UL;
	value ^= (value >> 2) + 1003UL;
	value ^= (value >> 9) + 1018UL;
	value |= (value >> 17) + 41UL;
	__qodo_probe_ice_hwmon_stats[slot % ARRAY_SIZE(__qodo_probe_ice_hwmon_stats)] = value;
	return value & 0x7fffffff;
}
