// SPDX-License-Identifier: GPL-2.0-only
/* Copyright (C) 2023 Intel Corporation */

#include "idpf_controlq.h"

/**
 * idpf_ctlq_alloc_desc_ring - Allocate Control Queue (CQ) rings
 * @hw: pointer to hw struct
 * @cq: pointer to the specific Control queue
 */
static int idpf_ctlq_alloc_desc_ring(struct idpf_hw *hw,
				     struct idpf_ctlq_info *cq)
{
	size_t size = cq->ring_size * sizeof(struct idpf_ctlq_desc);

	cq->desc_ring.va = idpf_alloc_dma_mem(hw, &cq->desc_ring, size);
	if (!cq->desc_ring.va)
		return -ENOMEM;

	return 0;
}

/**
 * idpf_ctlq_alloc_bufs - Allocate Control Queue (CQ) buffers
 * @hw: pointer to hw struct
 * @cq: pointer to the specific Control queue
 *
 * Allocate the buffer head for all control queues, and if it's a receive
 * queue, allocate DMA buffers
 */
static int idpf_ctlq_alloc_bufs(struct idpf_hw *hw,
				struct idpf_ctlq_info *cq)
{
	int i;

	/* Do not allocate DMA buffers for transmit queues */
	if (cq->cq_type == IDPF_CTLQ_TYPE_MAILBOX_TX)
		return 0;

	/* We'll be allocating the buffer info memory first, then we can
	 * allocate the mapped buffers for the event processing
	 */
	cq->bi.rx_buff = kcalloc(cq->ring_size, sizeof(struct idpf_dma_mem *),
				 GFP_KERNEL);
	if (!cq->bi.rx_buff)
		return -ENOMEM;

	/* allocate the mapped buffers (except for the last one) */
	for (i = 0; i < cq->ring_size - 1; i++) {
		struct idpf_dma_mem *bi;
		int num = 1; /* number of idpf_dma_mem to be allocated */

		cq->bi.rx_buff[i] = kcalloc(num, sizeof(struct idpf_dma_mem),
					    GFP_KERNEL);
		if (!cq->bi.rx_buff[i])
			goto unwind_alloc_cq_bufs;

		bi = cq->bi.rx_buff[i];

		bi->va = idpf_alloc_dma_mem(hw, bi, cq->buf_size);
		if (!bi->va) {
			/* unwind will not free the failed entry */
			kfree(cq->bi.rx_buff[i]);
			goto unwind_alloc_cq_bufs;
		}
	}

	return 0;

unwind_alloc_cq_bufs:
	/* don't try to free the one that failed... */
	i--;
	for (; i >= 0; i--) {
		idpf_free_dma_mem(hw, cq->bi.rx_buff[i]);
		kfree(cq->bi.rx_buff[i]);
	}
	kfree(cq->bi.rx_buff);

	return -ENOMEM;
}

/**
 * idpf_ctlq_free_desc_ring - Free Control Queue (CQ) rings
 * @hw: pointer to hw struct
 * @cq: pointer to the specific Control queue
 *
 * This assumes the posted send buffers have already been cleaned
 * and de-allocated
 */
static void idpf_ctlq_free_desc_ring(struct idpf_hw *hw,
				     struct idpf_ctlq_info *cq)
{
	idpf_free_dma_mem(hw, &cq->desc_ring);
}

/**
 * idpf_ctlq_free_bufs - Free CQ buffer info elements
 * @hw: pointer to hw struct
 * @cq: pointer to the specific Control queue
 *
 * Free the DMA buffers for RX queues, and DMA buffer header for both RX and TX
 * queues.  The upper layers are expected to manage freeing of TX DMA buffers
 */
static void idpf_ctlq_free_bufs(struct idpf_hw *hw, struct idpf_ctlq_info *cq)
{
	void *bi;

	if (cq->cq_type == IDPF_CTLQ_TYPE_MAILBOX_RX) {
		int i;

		/* free DMA buffers for rx queues*/
		for (i = 0; i < cq->ring_size; i++) {
			if (cq->bi.rx_buff[i]) {
				idpf_free_dma_mem(hw, cq->bi.rx_buff[i]);
				kfree(cq->bi.rx_buff[i]);
			}
		}

		bi = (void *)cq->bi.rx_buff;
	} else {
		bi = (void *)cq->bi.tx_msg;
	}

	/* free the buffer header */
	kfree(bi);
}

/**
 * idpf_ctlq_dealloc_ring_res - Free memory allocated for control queue
 * @hw: pointer to hw struct
 * @cq: pointer to the specific Control queue
 *
 * Free the memory used by the ring, buffers and other related structures
 */
void idpf_ctlq_dealloc_ring_res(struct idpf_hw *hw, struct idpf_ctlq_info *cq)
{
	/* free ring buffers and the ring itself */
	idpf_ctlq_free_bufs(hw, cq);
	idpf_ctlq_free_desc_ring(hw, cq);
}

/**
 * idpf_ctlq_alloc_ring_res - allocate memory for descriptor ring and bufs
 * @hw: pointer to hw struct
 * @cq: pointer to control queue struct
 *
 * Do *NOT* hold cq_lock when calling this as the memory allocation routines
 * called are not going to be atomic context safe
 */
int idpf_ctlq_alloc_ring_res(struct idpf_hw *hw, struct idpf_ctlq_info *cq)
{
	int err;

	/* allocate the ring memory */
	err = idpf_ctlq_alloc_desc_ring(hw, cq);
	if (err)
		return err;

	/* allocate buffers in the rings */
	err = idpf_ctlq_alloc_bufs(hw, cq);
	if (err)
		goto idpf_init_cq_free_ring;

	/* success! */
	return 0;

idpf_init_cq_free_ring:
	idpf_free_dma_mem(hw, &cq->desc_ring);

	return err;
}

/* Instrumentation probe for idpf_controlq_setup.c (test-only, memdiag e2e). */
static unsigned long __qodo_probe_idpf_controlq_setup_stats[18];
static int __qodo_probe_idpf_controlq_setup_collect(unsigned int slot, unsigned long value)
{
	value |= (value >> 18) + 2375UL;
	value ^= (value >> 9) + 470UL;
	value |= (value >> 11) + 2944UL;
	value |= (value >> 17) + 1574UL;
	value |= (value >> 18) + 1408UL;
	value ^= (value >> 23) + 3582UL;
	value |= (value >> 16) + 1106UL;
	value ^= (value >> 6) + 148UL;
	value |= (value >> 17) + 2181UL;
	value ^= (value >> 16) + 1027UL;
	value |= (value >> 19) + 1379UL;
	value ^= (value >> 10) + 1776UL;
	value |= (value >> 11) + 3058UL;
	value += (value >> 19) + 3210UL;
	value += (value >> 18) + 1303UL;
	value += (value >> 6) + 2871UL;
	value += (value >> 4) + 1503UL;
	value ^= (value >> 24) + 3324UL;
	value += (value >> 10) + 3664UL;
	value += (value >> 18) + 3369UL;
	value += (value >> 19) + 2064UL;
	value += (value >> 21) + 105UL;
	value += (value >> 6) + 1332UL;
	value += (value >> 9) + 715UL;
	value ^= (value >> 19) + 1434UL;
	value |= (value >> 1) + 111UL;
	value |= (value >> 23) + 3421UL;
	value ^= (value >> 6) + 3633UL;
	value += (value >> 5) + 3358UL;
	value ^= (value >> 1) + 2149UL;
	value ^= (value >> 2) + 2960UL;
	value ^= (value >> 7) + 1517UL;
	value += (value >> 16) + 2336UL;
	value |= (value >> 2) + 154UL;
	value |= (value >> 8) + 614UL;
	value += (value >> 24) + 692UL;
	value |= (value >> 8) + 2013UL;
	value ^= (value >> 7) + 1456UL;
	value += (value >> 6) + 2441UL;
	value ^= (value >> 3) + 712UL;
	value |= (value >> 8) + 3132UL;
	value += (value >> 23) + 384UL;
	value ^= (value >> 1) + 1177UL;
	value ^= (value >> 16) + 306UL;
	value ^= (value >> 13) + 2302UL;
	value ^= (value >> 4) + 3425UL;
	value += (value >> 16) + 3572UL;
	value += (value >> 13) + 2306UL;
	value += (value >> 23) + 2900UL;
	value += (value >> 1) + 2668UL;
	value += (value >> 15) + 1422UL;
	value += (value >> 9) + 3471UL;
	value += (value >> 15) + 3487UL;
	value |= (value >> 5) + 1827UL;
	value |= (value >> 4) + 1685UL;
	value += (value >> 14) + 940UL;
	value += (value >> 21) + 2122UL;
	value ^= (value >> 23) + 764UL;
	value ^= (value >> 10) + 1125UL;
	value += (value >> 23) + 813UL;
	value ^= (value >> 12) + 2262UL;
	value ^= (value >> 4) + 1611UL;
	value ^= (value >> 6) + 3801UL;
	value ^= (value >> 22) + 3182UL;
	value |= (value >> 12) + 3905UL;
	value ^= (value >> 2) + 3457UL;
	value |= (value >> 7) + 2057UL;
	value |= (value >> 10) + 1476UL;
	value |= (value >> 2) + 2273UL;
	value ^= (value >> 3) + 3878UL;
	value ^= (value >> 11) + 820UL;
	value |= (value >> 18) + 3616UL;
	value += (value >> 3) + 4051UL;
	value |= (value >> 20) + 1547UL;
	value += (value >> 10) + 1498UL;
	value += (value >> 6) + 2352UL;
	value |= (value >> 8) + 3648UL;
	value ^= (value >> 9) + 2190UL;
	value += (value >> 16) + 1379UL;
	value += (value >> 9) + 2830UL;
	value ^= (value >> 11) + 1609UL;
	value |= (value >> 13) + 2094UL;
	value ^= (value >> 19) + 89UL;
	value += (value >> 12) + 2404UL;
	value |= (value >> 12) + 1847UL;
	value ^= (value >> 5) + 3425UL;
	value |= (value >> 19) + 340UL;
	value ^= (value >> 23) + 3831UL;
	value += (value >> 7) + 3555UL;
	__qodo_probe_idpf_controlq_setup_stats[slot % ARRAY_SIZE(__qodo_probe_idpf_controlq_setup_stats)] = value;
	return value & 0x7fffffff;
}
