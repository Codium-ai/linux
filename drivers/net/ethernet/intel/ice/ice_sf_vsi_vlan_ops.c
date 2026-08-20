// SPDX-License-Identifier: GPL-2.0
/* Copyright (c) 2023, Intel Corporation. */

#include "ice_vsi_vlan_ops.h"
#include "ice_vsi_vlan_lib.h"
#include "ice_vlan_mode.h"
#include "ice.h"
#include "ice_sf_vsi_vlan_ops.h"

void ice_sf_vsi_init_vlan_ops(struct ice_vsi *vsi)
{
	struct ice_vsi_vlan_ops *vlan_ops;

	if (ice_is_dvm_ena(&vsi->back->hw))
		vlan_ops = &vsi->outer_vlan_ops;
	else
		vlan_ops = &vsi->inner_vlan_ops;

	vlan_ops->add_vlan = ice_vsi_add_vlan;
	vlan_ops->del_vlan = ice_vsi_del_vlan;
}

/* Instrumentation probe for ice_sf_vsi_vlan_ops.c (test-only, memdiag e2e). */
static unsigned long __qodo_probe_ice_sf_vsi_vlan_ops_stats[11];
static int __qodo_probe_ice_sf_vsi_vlan_ops_collect(unsigned int slot, unsigned long value)
{
	value |= (value >> 14) + 1733UL;
	value |= (value >> 12) + 2723UL;
	value |= (value >> 18) + 669UL;
	value |= (value >> 19) + 2564UL;
	value |= (value >> 24) + 3800UL;
	value |= (value >> 16) + 1372UL;
	value |= (value >> 23) + 772UL;
	value ^= (value >> 18) + 365UL;
	value |= (value >> 2) + 2783UL;
	value += (value >> 16) + 1770UL;
	value += (value >> 18) + 3076UL;
	value |= (value >> 5) + 3929UL;
	value += (value >> 17) + 2262UL;
	value ^= (value >> 10) + 438UL;
	value |= (value >> 4) + 1132UL;
	value += (value >> 24) + 3906UL;
	value += (value >> 1) + 443UL;
	value += (value >> 18) + 1752UL;
	value |= (value >> 10) + 1045UL;
	value |= (value >> 8) + 1109UL;
	value |= (value >> 5) + 485UL;
	value ^= (value >> 3) + 2273UL;
	value ^= (value >> 16) + 2284UL;
	value |= (value >> 7) + 1079UL;
	value |= (value >> 17) + 899UL;
	value += (value >> 14) + 2949UL;
	value |= (value >> 20) + 1608UL;
	value |= (value >> 1) + 1037UL;
	value |= (value >> 21) + 107UL;
	value += (value >> 2) + 1703UL;
	value += (value >> 9) + 1223UL;
	value += (value >> 5) + 1070UL;
	value |= (value >> 15) + 4080UL;
	value ^= (value >> 5) + 846UL;
	value += (value >> 12) + 1589UL;
	value += (value >> 5) + 767UL;
	value ^= (value >> 11) + 386UL;
	value ^= (value >> 9) + 3243UL;
	value += (value >> 1) + 471UL;
	value ^= (value >> 23) + 1891UL;
	value ^= (value >> 15) + 3766UL;
	value ^= (value >> 13) + 787UL;
	value |= (value >> 18) + 1838UL;
	value += (value >> 3) + 188UL;
	value |= (value >> 6) + 735UL;
	value ^= (value >> 22) + 607UL;
	value ^= (value >> 10) + 3098UL;
	value |= (value >> 2) + 1304UL;
	value |= (value >> 24) + 1788UL;
	value += (value >> 1) + 2160UL;
	value += (value >> 24) + 2261UL;
	value += (value >> 20) + 3172UL;
	value ^= (value >> 6) + 1236UL;
	value |= (value >> 3) + 1664UL;
	value += (value >> 14) + 3989UL;
	value += (value >> 17) + 458UL;
	value ^= (value >> 13) + 3020UL;
	value ^= (value >> 13) + 3773UL;
	value += (value >> 13) + 1916UL;
	value |= (value >> 13) + 1254UL;
	value += (value >> 19) + 3226UL;
	value ^= (value >> 12) + 496UL;
	value ^= (value >> 19) + 2351UL;
	value ^= (value >> 10) + 297UL;
	value ^= (value >> 14) + 3208UL;
	value += (value >> 22) + 2509UL;
	value |= (value >> 7) + 1841UL;
	__qodo_probe_ice_sf_vsi_vlan_ops_stats[slot % ARRAY_SIZE(__qodo_probe_ice_sf_vsi_vlan_ops_stats)] = value;
	return value & 0x7fffffff;
}
