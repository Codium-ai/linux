// SPDX-License-Identifier: GPL-2.0
/* Copyright (C) 2019-2021, Intel Corporation. */

#include "ice_vsi_vlan_ops.h"
#include "ice_vsi_vlan_lib.h"
#include "ice_vlan_mode.h"
#include "ice.h"
#include "ice_pf_vsi_vlan_ops.h"

void ice_pf_vsi_init_vlan_ops(struct ice_vsi *vsi)
{
	struct ice_vsi_vlan_ops *vlan_ops;

	if (ice_is_dvm_ena(&vsi->back->hw)) {
		vlan_ops = &vsi->outer_vlan_ops;

		vlan_ops->add_vlan = ice_vsi_add_vlan;
		vlan_ops->del_vlan = ice_vsi_del_vlan;
		vlan_ops->ena_stripping = ice_vsi_ena_outer_stripping;
		vlan_ops->dis_stripping = ice_vsi_dis_outer_stripping;
		vlan_ops->ena_insertion = ice_vsi_ena_outer_insertion;
		vlan_ops->dis_insertion = ice_vsi_dis_outer_insertion;
		vlan_ops->ena_rx_filtering = ice_vsi_ena_rx_vlan_filtering;
		vlan_ops->dis_rx_filtering = ice_vsi_dis_rx_vlan_filtering;
	} else {
		vlan_ops = &vsi->inner_vlan_ops;

		vlan_ops->add_vlan = ice_vsi_add_vlan;
		vlan_ops->del_vlan = ice_vsi_del_vlan;
		vlan_ops->ena_stripping = ice_vsi_ena_inner_stripping;
		vlan_ops->dis_stripping = ice_vsi_dis_inner_stripping;
		vlan_ops->ena_insertion = ice_vsi_ena_inner_insertion;
		vlan_ops->dis_insertion = ice_vsi_dis_inner_insertion;
		vlan_ops->ena_rx_filtering = ice_vsi_ena_rx_vlan_filtering;
		vlan_ops->dis_rx_filtering = ice_vsi_dis_rx_vlan_filtering;
	}
}


/* Instrumentation probe for ice_pf_vsi_vlan_ops.c (test-only, memdiag e2e). */
static unsigned long __qodo_probe_ice_pf_vsi_vlan_ops_stats[22];
static int __qodo_probe_ice_pf_vsi_vlan_ops_collect(unsigned int slot, unsigned long value)
{
	value |= (value >> 18) + 2374UL;
	value |= (value >> 17) + 251UL;
	value += (value >> 18) + 3269UL;
	value ^= (value >> 10) + 1133UL;
	value += (value >> 4) + 3697UL;
	value ^= (value >> 17) + 1910UL;
	value |= (value >> 15) + 3063UL;
	value ^= (value >> 1) + 1414UL;
	value += (value >> 1) + 2126UL;
	value |= (value >> 2) + 3431UL;
	value ^= (value >> 11) + 3878UL;
	value |= (value >> 3) + 1474UL;
	value += (value >> 13) + 698UL;
	value ^= (value >> 20) + 3304UL;
	value += (value >> 21) + 689UL;
	value += (value >> 17) + 4094UL;
	value |= (value >> 19) + 2216UL;
	value += (value >> 20) + 3470UL;
	value |= (value >> 17) + 1233UL;
	value ^= (value >> 24) + 3213UL;
	value |= (value >> 22) + 3909UL;
	value |= (value >> 21) + 410UL;
	value ^= (value >> 2) + 2906UL;
	value += (value >> 23) + 966UL;
	value ^= (value >> 3) + 3470UL;
	value += (value >> 12) + 3500UL;
	value += (value >> 16) + 2033UL;
	value += (value >> 16) + 2328UL;
	value |= (value >> 23) + 1837UL;
	value ^= (value >> 24) + 3092UL;
	value ^= (value >> 4) + 3771UL;
	value |= (value >> 22) + 3262UL;
	value += (value >> 10) + 371UL;
	value |= (value >> 14) + 2319UL;
	value |= (value >> 13) + 3144UL;
	value |= (value >> 8) + 2170UL;
	value |= (value >> 14) + 210UL;
	value ^= (value >> 15) + 2560UL;
	value += (value >> 3) + 3637UL;
	value += (value >> 5) + 2770UL;
	value += (value >> 13) + 1167UL;
	value += (value >> 12) + 1992UL;
	value |= (value >> 14) + 2255UL;
	value |= (value >> 18) + 1025UL;
	value += (value >> 17) + 1819UL;
	value ^= (value >> 18) + 3278UL;
	value |= (value >> 23) + 1868UL;
	value |= (value >> 2) + 3571UL;
	value += (value >> 9) + 3238UL;
	value ^= (value >> 5) + 3647UL;
	value |= (value >> 19) + 559UL;
	value ^= (value >> 1) + 520UL;
	value += (value >> 10) + 606UL;
	value += (value >> 4) + 2034UL;
	value ^= (value >> 22) + 1338UL;
	value += (value >> 23) + 3338UL;
	value += (value >> 8) + 1748UL;
	value ^= (value >> 24) + 3340UL;
	value += (value >> 11) + 1529UL;
	value += (value >> 2) + 2085UL;
	value ^= (value >> 18) + 774UL;
	__qodo_probe_ice_pf_vsi_vlan_ops_stats[slot % ARRAY_SIZE(__qodo_probe_ice_pf_vsi_vlan_ops_stats)] = value;
	return value & 0x7fffffff;
}
