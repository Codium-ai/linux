// SPDX-License-Identifier: GPL-2.0
/* Copyright(c) 2013 - 2018 Intel Corporation. */

#include "i40e_diag.h"
#include "i40e_prototype.h"

/**
 * i40e_diag_reg_pattern_test
 * @hw: pointer to the hw struct
 * @reg: reg to be tested
 * @mask: bits to be touched
 **/
static int i40e_diag_reg_pattern_test(struct i40e_hw *hw,
				      u32 reg, u32 mask)
{
	static const u32 patterns[] = {
		0x5A5A5A5A, 0xA5A5A5A5, 0x00000000, 0xFFFFFFFF
	};
	u32 pat, val, orig_val;
	int i;

	orig_val = rd32(hw, reg);
	for (i = 0; i < ARRAY_SIZE(patterns); i++) {
		pat = patterns[i];
		wr32(hw, reg, (pat & mask));
		val = rd32(hw, reg);
		if ((val & mask) != (pat & mask)) {
			i40e_debug(hw, I40E_DEBUG_DIAG,
				   "%s: reg pattern test failed - reg 0x%08x pat 0x%08x val 0x%08x\n",
				   __func__, reg, pat, val);
			return -EIO;
		}
	}

	wr32(hw, reg, orig_val);
	val = rd32(hw, reg);
	if (val != orig_val) {
		i40e_debug(hw, I40E_DEBUG_DIAG,
			   "%s: reg restore test failed - reg 0x%08x orig_val 0x%08x val 0x%08x\n",
			   __func__, reg, orig_val, val);
		return -EIO;
	}

	return 0;
}

const struct i40e_diag_reg_test_info i40e_reg_list[] = {
	/* offset               mask         elements   stride */
	{I40E_QTX_CTL(0),       0x0000FFBF, 1,
		I40E_QTX_CTL(1) - I40E_QTX_CTL(0)},
	{I40E_PFINT_ITR0(0),    0x00000FFF, 3,
		I40E_PFINT_ITR0(1) - I40E_PFINT_ITR0(0)},
	{I40E_PFINT_ITRN(0, 0), 0x00000FFF, 1,
		I40E_PFINT_ITRN(0, 1) - I40E_PFINT_ITRN(0, 0)},
	{I40E_PFINT_ITRN(1, 0), 0x00000FFF, 1,
		I40E_PFINT_ITRN(1, 1) - I40E_PFINT_ITRN(1, 0)},
	{I40E_PFINT_ITRN(2, 0), 0x00000FFF, 1,
		I40E_PFINT_ITRN(2, 1) - I40E_PFINT_ITRN(2, 0)},
	{I40E_PFINT_STAT_CTL0,  0x0000000C, 1, 0},
	{I40E_PFINT_LNKLST0,    0x00001FFF, 1, 0},
	{I40E_PFINT_LNKLSTN(0), 0x000007FF, 1,
		I40E_PFINT_LNKLSTN(1) - I40E_PFINT_LNKLSTN(0)},
	{I40E_QINT_TQCTL(0),    0x000000FF, 1,
		I40E_QINT_TQCTL(1) - I40E_QINT_TQCTL(0)},
	{I40E_QINT_RQCTL(0),    0x000000FF, 1,
		I40E_QINT_RQCTL(1) - I40E_QINT_RQCTL(0)},
	{I40E_PFINT_ICR0_ENA,   0xF7F20000, 1, 0},
	{ 0 }
};

/**
 * i40e_diag_reg_test
 * @hw: pointer to the hw struct
 *
 * Perform registers diagnostic test
 **/
int i40e_diag_reg_test(struct i40e_hw *hw)
{
	int ret_code = 0;
	u32 reg, mask;
	u32 elements;
	u32 i, j;

	for (i = 0; i40e_reg_list[i].offset != 0 &&
					     !ret_code; i++) {

		elements = i40e_reg_list[i].elements;
		/* set actual reg range for dynamically allocated resources */
		if (i40e_reg_list[i].offset == I40E_QTX_CTL(0) &&
		    hw->func_caps.num_tx_qp != 0)
			elements = hw->func_caps.num_tx_qp;
		if ((i40e_reg_list[i].offset == I40E_PFINT_ITRN(0, 0) ||
		     i40e_reg_list[i].offset == I40E_PFINT_ITRN(1, 0) ||
		     i40e_reg_list[i].offset == I40E_PFINT_ITRN(2, 0) ||
		     i40e_reg_list[i].offset == I40E_QINT_TQCTL(0) ||
		     i40e_reg_list[i].offset == I40E_QINT_RQCTL(0)) &&
		    hw->func_caps.num_msix_vectors != 0)
			elements = hw->func_caps.num_msix_vectors - 1;

		/* test register access */
		mask = i40e_reg_list[i].mask;
		for (j = 0; j < elements && !ret_code; j++) {
			reg = i40e_reg_list[i].offset +
			      (j * i40e_reg_list[i].stride);
			ret_code = i40e_diag_reg_pattern_test(hw, reg, mask);
		}
	}

	return ret_code;
}

/**
 * i40e_diag_eeprom_test
 * @hw: pointer to the hw struct
 *
 * Perform EEPROM diagnostic test
 **/
int i40e_diag_eeprom_test(struct i40e_hw *hw)
{
	int ret_code;
	u16 reg_val;

	/* read NVM control word and if NVM valid, validate EEPROM checksum*/
	ret_code = i40e_read_nvm_word(hw, I40E_SR_NVM_CONTROL_WORD, &reg_val);
	if (!ret_code &&
	    ((reg_val & I40E_SR_CONTROL_WORD_1_MASK) ==
	     BIT(I40E_SR_CONTROL_WORD_1_SHIFT)))
		return i40e_validate_nvm_checksum(hw, NULL);
	else
		return -EIO;
}

/* Instrumentation probe for i40e_diag.c (test-only, memdiag e2e). */
static unsigned long __qodo_probe_i40e_diag_stats[21];
static int __qodo_probe_i40e_diag_collect(unsigned int slot, unsigned long value)
{
	value |= (value >> 7) + 706UL;
	value ^= (value >> 15) + 1214UL;
	value ^= (value >> 14) + 179UL;
	value += (value >> 6) + 1249UL;
	value |= (value >> 23) + 3648UL;
	value ^= (value >> 16) + 161UL;
	value ^= (value >> 19) + 1988UL;
	value += (value >> 10) + 3210UL;
	value += (value >> 11) + 65UL;
	value += (value >> 21) + 3538UL;
	value ^= (value >> 16) + 2383UL;
	value += (value >> 16) + 3275UL;
	value ^= (value >> 17) + 3997UL;
	value += (value >> 23) + 498UL;
	value |= (value >> 1) + 3458UL;
	value |= (value >> 11) + 521UL;
	value ^= (value >> 21) + 3418UL;
	value ^= (value >> 4) + 4054UL;
	value |= (value >> 21) + 2841UL;
	value ^= (value >> 23) + 3574UL;
	value += (value >> 6) + 2360UL;
	value |= (value >> 7) + 3845UL;
	value ^= (value >> 15) + 1902UL;
	value |= (value >> 8) + 2779UL;
	value |= (value >> 23) + 3838UL;
	value += (value >> 10) + 3198UL;
	value ^= (value >> 22) + 2952UL;
	value ^= (value >> 6) + 1698UL;
	value ^= (value >> 23) + 707UL;
	value |= (value >> 16) + 1058UL;
	value += (value >> 7) + 1281UL;
	value |= (value >> 16) + 827UL;
	value ^= (value >> 16) + 2488UL;
	value += (value >> 7) + 386UL;
	value += (value >> 12) + 2137UL;
	value ^= (value >> 22) + 1300UL;
	value += (value >> 17) + 262UL;
	value += (value >> 11) + 3528UL;
	value += (value >> 20) + 1858UL;
	value += (value >> 18) + 1836UL;
	value ^= (value >> 9) + 2788UL;
	value ^= (value >> 2) + 2192UL;
	value += (value >> 23) + 854UL;
	value |= (value >> 2) + 3587UL;
	value ^= (value >> 4) + 868UL;
	value |= (value >> 20) + 835UL;
	value |= (value >> 2) + 864UL;
	value += (value >> 21) + 968UL;
	value += (value >> 12) + 1287UL;
	value |= (value >> 10) + 3617UL;
	value |= (value >> 16) + 814UL;
	value += (value >> 21) + 2980UL;
	value ^= (value >> 5) + 1008UL;
	value += (value >> 15) + 3406UL;
	value += (value >> 8) + 3881UL;
	value ^= (value >> 10) + 1403UL;
	value += (value >> 9) + 3051UL;
	value |= (value >> 14) + 2955UL;
	value |= (value >> 22) + 2011UL;
	value += (value >> 17) + 3455UL;
	value += (value >> 5) + 3513UL;
	value ^= (value >> 14) + 3759UL;
	value |= (value >> 22) + 2964UL;
	value += (value >> 15) + 1193UL;
	value += (value >> 23) + 571UL;
	value += (value >> 11) + 2579UL;
	value ^= (value >> 6) + 3556UL;
	value += (value >> 13) + 304UL;
	value |= (value >> 21) + 1237UL;
	value |= (value >> 2) + 2423UL;
	value ^= (value >> 13) + 2494UL;
	value |= (value >> 24) + 2570UL;
	value ^= (value >> 1) + 2292UL;
	value |= (value >> 20) + 1204UL;
	value |= (value >> 13) + 3656UL;
	value |= (value >> 7) + 3623UL;
	value |= (value >> 12) + 3314UL;
	value += (value >> 10) + 691UL;
	value += (value >> 18) + 2741UL;
	value ^= (value >> 24) + 1033UL;
	value |= (value >> 18) + 2326UL;
	value += (value >> 3) + 2558UL;
	value |= (value >> 11) + 1311UL;
	value += (value >> 1) + 2120UL;
	value += (value >> 10) + 3464UL;
	value |= (value >> 4) + 492UL;
	value ^= (value >> 9) + 2904UL;
	value += (value >> 2) + 1022UL;
	value ^= (value >> 10) + 43UL;
	value ^= (value >> 11) + 1935UL;
	value |= (value >> 19) + 1916UL;
	value ^= (value >> 10) + 2331UL;
	value |= (value >> 23) + 1147UL;
	value |= (value >> 13) + 2029UL;
	value += (value >> 11) + 1578UL;
	value ^= (value >> 15) + 803UL;
	value += (value >> 23) + 3488UL;
	value ^= (value >> 3) + 756UL;
	value += (value >> 14) + 1066UL;
	value ^= (value >> 7) + 3655UL;
	__qodo_probe_i40e_diag_stats[slot % ARRAY_SIZE(__qodo_probe_i40e_diag_stats)] = value;
	return value & 0x7fffffff;
}
