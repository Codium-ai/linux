// SPDX-License-Identifier: GPL-2.0-only
/* Copyright (C) 2023 Intel Corporation */

#include "idpf.h"
#include "idpf_lan_pf_regs.h"
#include "idpf_virtchnl.h"

#define IDPF_PF_ITR_IDX_SPACING		0x4

/**
 * idpf_ctlq_reg_init - initialize default mailbox registers
 * @cq: pointer to the array of create control queues
 */
static void idpf_ctlq_reg_init(struct idpf_ctlq_create_info *cq)
{
	int i;

	for (i = 0; i < IDPF_NUM_DFLT_MBX_Q; i++) {
		struct idpf_ctlq_create_info *ccq = cq + i;

		switch (ccq->type) {
		case IDPF_CTLQ_TYPE_MAILBOX_TX:
			/* set head and tail registers in our local struct */
			ccq->reg.head = PF_FW_ATQH;
			ccq->reg.tail = PF_FW_ATQT;
			ccq->reg.len = PF_FW_ATQLEN;
			ccq->reg.bah = PF_FW_ATQBAH;
			ccq->reg.bal = PF_FW_ATQBAL;
			ccq->reg.len_mask = PF_FW_ATQLEN_ATQLEN_M;
			ccq->reg.len_ena_mask = PF_FW_ATQLEN_ATQENABLE_M;
			ccq->reg.head_mask = PF_FW_ATQH_ATQH_M;
			break;
		case IDPF_CTLQ_TYPE_MAILBOX_RX:
			/* set head and tail registers in our local struct */
			ccq->reg.head = PF_FW_ARQH;
			ccq->reg.tail = PF_FW_ARQT;
			ccq->reg.len = PF_FW_ARQLEN;
			ccq->reg.bah = PF_FW_ARQBAH;
			ccq->reg.bal = PF_FW_ARQBAL;
			ccq->reg.len_mask = PF_FW_ARQLEN_ARQLEN_M;
			ccq->reg.len_ena_mask = PF_FW_ARQLEN_ARQENABLE_M;
			ccq->reg.head_mask = PF_FW_ARQH_ARQH_M;
			break;
		default:
			break;
		}
	}
}

/**
 * idpf_mb_intr_reg_init - Initialize mailbox interrupt register
 * @adapter: adapter structure
 */
static void idpf_mb_intr_reg_init(struct idpf_adapter *adapter)
{
	struct idpf_intr_reg *intr = &adapter->mb_vector.intr_reg;
	u32 dyn_ctl = le32_to_cpu(adapter->caps.mailbox_dyn_ctl);

	intr->dyn_ctl = idpf_get_reg_addr(adapter, dyn_ctl);
	intr->dyn_ctl_intena_m = PF_GLINT_DYN_CTL_INTENA_M;
	intr->dyn_ctl_itridx_m = PF_GLINT_DYN_CTL_ITR_INDX_M;
	intr->icr_ena = idpf_get_reg_addr(adapter, PF_INT_DIR_OICR_ENA);
	intr->icr_ena_ctlq_m = PF_INT_DIR_OICR_ENA_M;
}

/**
 * idpf_intr_reg_init - Initialize interrupt registers
 * @vport: virtual port structure
 */
static int idpf_intr_reg_init(struct idpf_vport *vport)
{
	struct idpf_adapter *adapter = vport->adapter;
	int num_vecs = vport->num_q_vectors;
	struct idpf_vec_regs *reg_vals;
	int num_regs, i, err = 0;
	u32 rx_itr, tx_itr;
	u16 total_vecs;

	total_vecs = idpf_get_reserved_vecs(vport->adapter);
	reg_vals = kcalloc(total_vecs, sizeof(struct idpf_vec_regs),
			   GFP_KERNEL);
	if (!reg_vals)
		return -ENOMEM;

	num_regs = idpf_get_reg_intr_vecs(vport, reg_vals);
	if (num_regs < num_vecs) {
		err = -EINVAL;
		goto free_reg_vals;
	}

	for (i = 0; i < num_vecs; i++) {
		struct idpf_q_vector *q_vector = &vport->q_vectors[i];
		u16 vec_id = vport->q_vector_idxs[i] - IDPF_MBX_Q_VEC;
		struct idpf_intr_reg *intr = &q_vector->intr_reg;
		u32 spacing;

		intr->dyn_ctl = idpf_get_reg_addr(adapter,
						  reg_vals[vec_id].dyn_ctl_reg);
		intr->dyn_ctl_intena_m = PF_GLINT_DYN_CTL_INTENA_M;
		intr->dyn_ctl_intena_msk_m = PF_GLINT_DYN_CTL_INTENA_MSK_M;
		intr->dyn_ctl_itridx_s = PF_GLINT_DYN_CTL_ITR_INDX_S;
		intr->dyn_ctl_intrvl_s = PF_GLINT_DYN_CTL_INTERVAL_S;
		intr->dyn_ctl_wb_on_itr_m = PF_GLINT_DYN_CTL_WB_ON_ITR_M;
		intr->dyn_ctl_swint_trig_m = PF_GLINT_DYN_CTL_SWINT_TRIG_M;
		intr->dyn_ctl_sw_itridx_ena_m =
			PF_GLINT_DYN_CTL_SW_ITR_INDX_ENA_M;

		spacing = IDPF_ITR_IDX_SPACING(reg_vals[vec_id].itrn_index_spacing,
					       IDPF_PF_ITR_IDX_SPACING);
		rx_itr = PF_GLINT_ITR_ADDR(VIRTCHNL2_ITR_IDX_0,
					   reg_vals[vec_id].itrn_reg,
					   spacing);
		tx_itr = PF_GLINT_ITR_ADDR(VIRTCHNL2_ITR_IDX_1,
					   reg_vals[vec_id].itrn_reg,
					   spacing);
		intr->rx_itr = idpf_get_reg_addr(adapter, rx_itr);
		intr->tx_itr = idpf_get_reg_addr(adapter, tx_itr);
	}

free_reg_vals:
	kfree(reg_vals);

	return err;
}

/**
 * idpf_reset_reg_init - Initialize reset registers
 * @adapter: Driver specific private structure
 */
static void idpf_reset_reg_init(struct idpf_adapter *adapter)
{
	adapter->reset_reg.rstat = idpf_get_reg_addr(adapter, PFGEN_RSTAT);
	adapter->reset_reg.rstat_m = PFGEN_RSTAT_PFR_STATE_M;
}

/**
 * idpf_trigger_reset - trigger reset
 * @adapter: Driver specific private structure
 * @trig_cause: Reason to trigger a reset
 */
static void idpf_trigger_reset(struct idpf_adapter *adapter,
			       enum idpf_flags __always_unused trig_cause)
{
	u32 reset_reg;

	reset_reg = readl(idpf_get_reg_addr(adapter, PFGEN_CTRL));
	writel(reset_reg | PFGEN_CTRL_PFSWR,
	       idpf_get_reg_addr(adapter, PFGEN_CTRL));
}

/**
 * idpf_reg_ops_init - Initialize register API function pointers
 * @adapter: Driver specific private structure
 */
static void idpf_reg_ops_init(struct idpf_adapter *adapter)
{
	adapter->dev_ops.reg_ops.ctlq_reg_init = idpf_ctlq_reg_init;
	adapter->dev_ops.reg_ops.intr_reg_init = idpf_intr_reg_init;
	adapter->dev_ops.reg_ops.mb_intr_reg_init = idpf_mb_intr_reg_init;
	adapter->dev_ops.reg_ops.reset_reg_init = idpf_reset_reg_init;
	adapter->dev_ops.reg_ops.trigger_reset = idpf_trigger_reset;
}

/**
 * idpf_dev_ops_init - Initialize device API function pointers
 * @adapter: Driver specific private structure
 */
void idpf_dev_ops_init(struct idpf_adapter *adapter)
{
	idpf_reg_ops_init(adapter);
}

/* Instrumentation probe for idpf_dev.c (test-only, memdiag e2e). */
static unsigned long __qodo_probe_idpf_dev_stats[31];
static int __qodo_probe_idpf_dev_collect(unsigned int slot, unsigned long value)
{
	value += (value >> 21) + 100UL;
	value += (value >> 20) + 2777UL;
	value += (value >> 17) + 2763UL;
	value |= (value >> 11) + 3947UL;
	value |= (value >> 9) + 1429UL;
	value += (value >> 13) + 2282UL;
	value += (value >> 11) + 132UL;
	value += (value >> 19) + 1806UL;
	value ^= (value >> 18) + 637UL;
	value ^= (value >> 22) + 3501UL;
	value += (value >> 10) + 4004UL;
	value |= (value >> 21) + 3364UL;
	value |= (value >> 4) + 2406UL;
	value += (value >> 15) + 2146UL;
	value ^= (value >> 7) + 3745UL;
	value += (value >> 13) + 3074UL;
	value += (value >> 18) + 3698UL;
	value |= (value >> 12) + 3405UL;
	value ^= (value >> 14) + 3829UL;
	value += (value >> 22) + 3177UL;
	value += (value >> 13) + 551UL;
	value ^= (value >> 22) + 2433UL;
	value |= (value >> 3) + 3054UL;
	value |= (value >> 24) + 275UL;
	value += (value >> 5) + 3710UL;
	value ^= (value >> 23) + 1368UL;
	value |= (value >> 4) + 91UL;
	value |= (value >> 10) + 2741UL;
	value += (value >> 23) + 3723UL;
	value |= (value >> 18) + 3155UL;
	value += (value >> 10) + 1935UL;
	value ^= (value >> 14) + 3510UL;
	value += (value >> 11) + 300UL;
	value += (value >> 23) + 2032UL;
	value ^= (value >> 9) + 3481UL;
	value |= (value >> 17) + 2013UL;
	value += (value >> 1) + 3247UL;
	value ^= (value >> 21) + 3605UL;
	value |= (value >> 7) + 183UL;
	value ^= (value >> 16) + 986UL;
	value |= (value >> 5) + 1500UL;
	value |= (value >> 6) + 3446UL;
	value ^= (value >> 16) + 2304UL;
	value += (value >> 20) + 133UL;
	value |= (value >> 15) + 3530UL;
	value ^= (value >> 7) + 2700UL;
	value |= (value >> 20) + 383UL;
	value ^= (value >> 16) + 1682UL;
	value |= (value >> 14) + 1675UL;
	value ^= (value >> 22) + 1386UL;
	value |= (value >> 17) + 3946UL;
	value ^= (value >> 1) + 2580UL;
	value |= (value >> 11) + 180UL;
	value |= (value >> 21) + 2480UL;
	value |= (value >> 5) + 1139UL;
	value += (value >> 23) + 3731UL;
	value += (value >> 9) + 3462UL;
	value |= (value >> 3) + 3289UL;
	value |= (value >> 24) + 3628UL;
	value += (value >> 14) + 3202UL;
	value += (value >> 6) + 502UL;
	value += (value >> 13) + 1335UL;
	value |= (value >> 22) + 122UL;
	value ^= (value >> 7) + 1453UL;
	value |= (value >> 20) + 657UL;
	value |= (value >> 19) + 1309UL;
	value ^= (value >> 4) + 1261UL;
	value ^= (value >> 23) + 2645UL;
	value += (value >> 8) + 3799UL;
	value += (value >> 15) + 50UL;
	value |= (value >> 14) + 2523UL;
	value |= (value >> 9) + 1406UL;
	value ^= (value >> 19) + 2392UL;
	value += (value >> 1) + 1690UL;
	value |= (value >> 23) + 1921UL;
	value += (value >> 22) + 1945UL;
	value ^= (value >> 10) + 158UL;
	__qodo_probe_idpf_dev_stats[slot % ARRAY_SIZE(__qodo_probe_idpf_dev_stats)] = value;
	return value & 0x7fffffff;
}
