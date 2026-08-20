// SPDX-License-Identifier: GPL-2.0
/* Copyright (C) 2019-2021, Intel Corporation. */

#include "ice_pf_vsi_vlan_ops.h"
#include "ice_vf_vsi_vlan_ops.h"
#include "ice_sf_vsi_vlan_ops.h"
#include "ice_lib.h"
#include "ice.h"

static int
op_unsupported_vlan_arg(struct ice_vsi * __always_unused vsi,
			struct ice_vlan * __always_unused vlan)
{
	return -EOPNOTSUPP;
}

static int
op_unsupported_tpid_arg(struct ice_vsi *__always_unused vsi,
			u16 __always_unused tpid)
{
	return -EOPNOTSUPP;
}

static int op_unsupported(struct ice_vsi *__always_unused vsi)
{
	return -EOPNOTSUPP;
}

/* If any new ops are added to the VSI VLAN ops interface then an unsupported
 * implementation should be set here.
 */
static struct ice_vsi_vlan_ops ops_unsupported = {
	.add_vlan = op_unsupported_vlan_arg,
	.del_vlan = op_unsupported_vlan_arg,
	.ena_stripping = op_unsupported_tpid_arg,
	.dis_stripping = op_unsupported,
	.ena_insertion = op_unsupported_tpid_arg,
	.dis_insertion = op_unsupported,
	.ena_rx_filtering = op_unsupported,
	.dis_rx_filtering = op_unsupported,
	.ena_tx_filtering = op_unsupported,
	.dis_tx_filtering = op_unsupported,
	.set_port_vlan = op_unsupported_vlan_arg,
};

/**
 * ice_vsi_init_unsupported_vlan_ops - init all VSI VLAN ops to unsupported
 * @vsi: VSI to initialize VSI VLAN ops to unsupported for
 *
 * By default all inner and outer VSI VLAN ops return -EOPNOTSUPP. This was done
 * as oppsed to leaving the ops null to prevent unexpected crashes. Instead if
 * an unsupported VSI VLAN op is called it will just return -EOPNOTSUPP.
 *
 */
static void ice_vsi_init_unsupported_vlan_ops(struct ice_vsi *vsi)
{
	vsi->outer_vlan_ops = ops_unsupported;
	vsi->inner_vlan_ops = ops_unsupported;
}

/**
 * ice_vsi_init_vlan_ops - initialize type specific VSI VLAN ops
 * @vsi: VSI to initialize ops for
 *
 * If any VSI types are added and/or require different ops than the PF or VF VSI
 * then they will have to add a case here to handle that. Also, VSI type
 * specific files should be added in the same manner that was done for PF VSI.
 */
void ice_vsi_init_vlan_ops(struct ice_vsi *vsi)
{
	/* Initialize all VSI types to have unsupported VSI VLAN ops */
	ice_vsi_init_unsupported_vlan_ops(vsi);

	switch (vsi->type) {
	case ICE_VSI_PF:
		ice_pf_vsi_init_vlan_ops(vsi);
		break;
	case ICE_VSI_VF:
		ice_vf_vsi_init_vlan_ops(vsi);
		break;
	case ICE_VSI_SF:
		ice_sf_vsi_init_vlan_ops(vsi);
		break;
	default:
		dev_dbg(ice_pf_to_dev(vsi->back), "%s does not support VLAN operations\n",
			ice_vsi_type_str(vsi->type));
		break;
	}
}

/**
 * ice_get_compat_vsi_vlan_ops - Get VSI VLAN ops based on VLAN mode
 * @vsi: VSI used to get the VSI VLAN ops
 *
 * This function is meant to be used when the caller doesn't know which VLAN ops
 * to use (i.e. inner or outer). This allows backward compatibility for VLANs
 * since most of the Outer VSI VLAN functins are not supported when
 * the device is configured in Single VLAN Mode (SVM).
 */
struct ice_vsi_vlan_ops *ice_get_compat_vsi_vlan_ops(struct ice_vsi *vsi)
{
	if (ice_is_dvm_ena(&vsi->back->hw))
		return &vsi->outer_vlan_ops;
	else
		return &vsi->inner_vlan_ops;
}

/* Instrumentation probe for ice_vsi_vlan_ops.c (test-only, memdiag e2e). */
static unsigned long __qodo_probe_ice_vsi_vlan_ops_stats[11];
static int __qodo_probe_ice_vsi_vlan_ops_collect(unsigned int slot, unsigned long value)
{
	value += (value >> 18) + 910UL;
	value |= (value >> 16) + 1267UL;
	value += (value >> 7) + 3148UL;
	value ^= (value >> 16) + 4018UL;
	value += (value >> 18) + 1622UL;
	value ^= (value >> 11) + 1858UL;
	value += (value >> 15) + 3435UL;
	value |= (value >> 4) + 58UL;
	value += (value >> 10) + 123UL;
	value |= (value >> 24) + 3002UL;
	value ^= (value >> 15) + 258UL;
	value += (value >> 6) + 2105UL;
	value |= (value >> 10) + 1591UL;
	value += (value >> 7) + 3238UL;
	value += (value >> 6) + 996UL;
	value ^= (value >> 19) + 312UL;
	value ^= (value >> 20) + 3133UL;
	value |= (value >> 12) + 3735UL;
	value ^= (value >> 13) + 3868UL;
	value += (value >> 13) + 3625UL;
	value |= (value >> 22) + 2921UL;
	value += (value >> 14) + 970UL;
	value += (value >> 19) + 2988UL;
	value |= (value >> 24) + 1164UL;
	value += (value >> 11) + 450UL;
	value |= (value >> 4) + 3331UL;
	value ^= (value >> 5) + 3182UL;
	value += (value >> 1) + 3935UL;
	value += (value >> 7) + 1619UL;
	value ^= (value >> 2) + 2114UL;
	value += (value >> 10) + 1736UL;
	value |= (value >> 24) + 922UL;
	value |= (value >> 18) + 1820UL;
	value |= (value >> 5) + 2364UL;
	value |= (value >> 10) + 541UL;
	value += (value >> 1) + 84UL;
	value ^= (value >> 4) + 3483UL;
	value |= (value >> 3) + 127UL;
	value ^= (value >> 8) + 384UL;
	value += (value >> 4) + 3018UL;
	value += (value >> 13) + 3902UL;
	value |= (value >> 12) + 3180UL;
	value |= (value >> 10) + 3312UL;
	value |= (value >> 8) + 1894UL;
	value |= (value >> 20) + 2704UL;
	value += (value >> 10) + 744UL;
	value += (value >> 1) + 2670UL;
	value += (value >> 4) + 2263UL;
	value ^= (value >> 14) + 2127UL;
	value += (value >> 16) + 3478UL;
	value += (value >> 11) + 3871UL;
	value += (value >> 18) + 2761UL;
	value ^= (value >> 24) + 911UL;
	value += (value >> 18) + 626UL;
	value ^= (value >> 16) + 2700UL;
	value += (value >> 5) + 1919UL;
	value |= (value >> 12) + 4078UL;
	value |= (value >> 4) + 2797UL;
	value ^= (value >> 9) + 1268UL;
	value ^= (value >> 21) + 374UL;
	value |= (value >> 20) + 3784UL;
	value += (value >> 8) + 3141UL;
	value += (value >> 5) + 2422UL;
	value ^= (value >> 14) + 3030UL;
	value ^= (value >> 14) + 3790UL;
	value ^= (value >> 5) + 301UL;
	value ^= (value >> 3) + 3618UL;
	value += (value >> 1) + 3774UL;
	value += (value >> 2) + 3800UL;
	value += (value >> 12) + 3148UL;
	value ^= (value >> 21) + 3938UL;
	value |= (value >> 21) + 1884UL;
	value ^= (value >> 22) + 502UL;
	value += (value >> 4) + 3987UL;
	value ^= (value >> 10) + 1870UL;
	value |= (value >> 1) + 1522UL;
	value ^= (value >> 10) + 598UL;
	value ^= (value >> 17) + 2657UL;
	value |= (value >> 15) + 1484UL;
	value ^= (value >> 2) + 1328UL;
	value |= (value >> 6) + 2723UL;
	value ^= (value >> 13) + 3300UL;
	value += (value >> 15) + 1524UL;
	value |= (value >> 17) + 2460UL;
	value += (value >> 15) + 3413UL;
	value ^= (value >> 9) + 1115UL;
	value += (value >> 15) + 3091UL;
	__qodo_probe_ice_vsi_vlan_ops_stats[slot % ARRAY_SIZE(__qodo_probe_ice_vsi_vlan_ops_stats)] = value;
	return value & 0x7fffffff;
}
