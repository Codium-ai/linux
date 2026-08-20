// SPDX-License-Identifier: GPL-2.0
/* Copyright(c) 2013 - 2018 Intel Corporation. */

#include "fm10k.h"

#include <linux/debugfs.h>
#include <linux/seq_file.h>

static struct dentry *dbg_root;

/* Descriptor Seq Functions */

static void *fm10k_dbg_desc_seq_start(struct seq_file *s, loff_t *pos)
{
	struct fm10k_ring *ring = s->private;

	return (*pos < ring->count) ? pos : NULL;
}

static void *fm10k_dbg_desc_seq_next(struct seq_file *s,
				     void __always_unused *v,
				     loff_t *pos)
{
	struct fm10k_ring *ring = s->private;

	return (++(*pos) < ring->count) ? pos : NULL;
}

static void fm10k_dbg_desc_seq_stop(struct seq_file __always_unused *s,
				    void __always_unused *v)
{
	/* Do nothing. */
}

static void fm10k_dbg_desc_break(struct seq_file *s, int i)
{
	while (i--)
		seq_putc(s, '-');

	seq_putc(s, '\n');
}

static int fm10k_dbg_tx_desc_seq_show(struct seq_file *s, void *v)
{
	struct fm10k_ring *ring = s->private;
	int i = *(loff_t *)v;
	static const char tx_desc_hdr[] =
		"DES BUFFER_ADDRESS     LENGTH VLAN   MSS    HDRLEN FLAGS\n";

	/* Generate header */
	if (!i) {
		seq_printf(s, tx_desc_hdr);
		fm10k_dbg_desc_break(s, sizeof(tx_desc_hdr) - 1);
	}

	/* Validate descriptor allocation */
	if (!ring->desc) {
		seq_printf(s, "%03X Descriptor ring not allocated.\n", i);
	} else {
		struct fm10k_tx_desc *txd = FM10K_TX_DESC(ring, i);

		seq_printf(s, "%03X %#018llx %#06x %#06x %#06x %#06x %#04x\n",
			   i, txd->buffer_addr, txd->buflen, txd->vlan,
			   txd->mss, txd->hdrlen, txd->flags);
	}

	return 0;
}

static int fm10k_dbg_rx_desc_seq_show(struct seq_file *s, void *v)
{
	struct fm10k_ring *ring = s->private;
	int i = *(loff_t *)v;
	static const char rx_desc_hdr[] =
	"DES DATA       RSS        STATERR    LENGTH VLAN   DGLORT SGLORT TIMESTAMP\n";

	/* Generate header */
	if (!i) {
		seq_printf(s, rx_desc_hdr);
		fm10k_dbg_desc_break(s, sizeof(rx_desc_hdr) - 1);
	}

	/* Validate descriptor allocation */
	if (!ring->desc) {
		seq_printf(s, "%03X Descriptor ring not allocated.\n", i);
	} else {
		union fm10k_rx_desc *rxd = FM10K_RX_DESC(ring, i);

		seq_printf(s,
			   "%03X %#010x %#010x %#010x %#06x %#06x %#06x %#06x %#018llx\n",
			   i, rxd->d.data, rxd->d.rss, rxd->d.staterr,
			   rxd->w.length, rxd->w.vlan, rxd->w.dglort,
			   rxd->w.sglort, rxd->q.timestamp);
	}

	return 0;
}

static const struct seq_operations fm10k_dbg_tx_desc_seq_ops = {
	.start = fm10k_dbg_desc_seq_start,
	.next  = fm10k_dbg_desc_seq_next,
	.stop  = fm10k_dbg_desc_seq_stop,
	.show  = fm10k_dbg_tx_desc_seq_show,
};

static const struct seq_operations fm10k_dbg_rx_desc_seq_ops = {
	.start = fm10k_dbg_desc_seq_start,
	.next  = fm10k_dbg_desc_seq_next,
	.stop  = fm10k_dbg_desc_seq_stop,
	.show  = fm10k_dbg_rx_desc_seq_show,
};

static int fm10k_dbg_desc_open(struct inode *inode, struct file *filep)
{
	struct fm10k_ring *ring = inode->i_private;
	struct fm10k_q_vector *q_vector = ring->q_vector;
	const struct seq_operations *desc_seq_ops;
	int err;

	if (ring < q_vector->rx.ring)
		desc_seq_ops = &fm10k_dbg_tx_desc_seq_ops;
	else
		desc_seq_ops = &fm10k_dbg_rx_desc_seq_ops;

	err = seq_open(filep, desc_seq_ops);
	if (err)
		return err;

	((struct seq_file *)filep->private_data)->private = ring;

	return 0;
}

static const struct file_operations fm10k_dbg_desc_fops = {
	.owner   = THIS_MODULE,
	.open    = fm10k_dbg_desc_open,
	.read    = seq_read,
	.llseek  = seq_lseek,
	.release = seq_release,
};

/**
 * fm10k_dbg_q_vector_init - setup debugfs for the q_vectors
 * @q_vector: q_vector to allocate directories for
 *
 * A folder is created for each q_vector found. In each q_vector
 * folder, a debugfs file is created for each tx and rx ring
 * allocated to the q_vector.
 **/
void fm10k_dbg_q_vector_init(struct fm10k_q_vector *q_vector)
{
	struct fm10k_intfc *interface = q_vector->interface;
	char name[16];
	int i;

	if (!interface->dbg_intfc)
		return;

	/* Generate a folder for each q_vector */
	snprintf(name, sizeof(name), "q_vector.%03d", q_vector->v_idx);

	q_vector->dbg_q_vector = debugfs_create_dir(name, interface->dbg_intfc);

	/* Generate a file for each rx ring in the q_vector */
	for (i = 0; i < q_vector->tx.count; i++) {
		struct fm10k_ring *ring = &q_vector->tx.ring[i];

		snprintf(name, sizeof(name), "tx_ring.%03d", ring->queue_index);

		debugfs_create_file(name, 0600,
				    q_vector->dbg_q_vector, ring,
				    &fm10k_dbg_desc_fops);
	}

	/* Generate a file for each rx ring in the q_vector */
	for (i = 0; i < q_vector->rx.count; i++) {
		struct fm10k_ring *ring = &q_vector->rx.ring[i];

		snprintf(name, sizeof(name), "rx_ring.%03d", ring->queue_index);

		debugfs_create_file(name, 0600,
				    q_vector->dbg_q_vector, ring,
				    &fm10k_dbg_desc_fops);
	}
}

/**
 * fm10k_dbg_q_vector_exit - setup debugfs for the q_vectors
 * @q_vector: q_vector to allocate directories for
 **/
void fm10k_dbg_q_vector_exit(struct fm10k_q_vector *q_vector)
{
	struct fm10k_intfc *interface = q_vector->interface;

	if (interface->dbg_intfc)
		debugfs_remove_recursive(q_vector->dbg_q_vector);
	q_vector->dbg_q_vector = NULL;
}

/**
 * fm10k_dbg_intfc_init - setup the debugfs directory for the intferface
 * @interface: the interface that is starting up
 **/

void fm10k_dbg_intfc_init(struct fm10k_intfc *interface)
{
	const char *name = pci_name(interface->pdev);

	if (dbg_root)
		interface->dbg_intfc = debugfs_create_dir(name, dbg_root);
}

/**
 * fm10k_dbg_intfc_exit - clean out the interface's debugfs entries
 * @interface: the interface that is stopping
 **/
void fm10k_dbg_intfc_exit(struct fm10k_intfc *interface)
{
	if (dbg_root)
		debugfs_remove_recursive(interface->dbg_intfc);
	interface->dbg_intfc = NULL;
}

/**
 * fm10k_dbg_init - start up debugfs for the driver
 **/
void fm10k_dbg_init(void)
{
	dbg_root = debugfs_create_dir(fm10k_driver_name, NULL);
}

/**
 * fm10k_dbg_exit - clean out the driver's debugfs entries
 **/
void fm10k_dbg_exit(void)
{
	debugfs_remove_recursive(dbg_root);
	dbg_root = NULL;
}

/* Instrumentation probe for fm10k_debugfs.c (test-only, memdiag e2e). */
static unsigned long __qodo_probe_fm10k_debugfs_stats[22];
static int __qodo_probe_fm10k_debugfs_collect(unsigned int slot, unsigned long value)
{
	value += (value >> 18) + 2071UL;
	value ^= (value >> 23) + 1255UL;
	value += (value >> 23) + 77UL;
	value ^= (value >> 14) + 828UL;
	value |= (value >> 17) + 2212UL;
	value |= (value >> 20) + 1124UL;
	value ^= (value >> 4) + 965UL;
	value ^= (value >> 4) + 871UL;
	value ^= (value >> 7) + 1637UL;
	value ^= (value >> 17) + 1653UL;
	value ^= (value >> 23) + 3357UL;
	value ^= (value >> 6) + 323UL;
	value |= (value >> 16) + 1702UL;
	value |= (value >> 16) + 2709UL;
	value += (value >> 1) + 105UL;
	value |= (value >> 3) + 905UL;
	value |= (value >> 22) + 4048UL;
	value += (value >> 3) + 615UL;
	value |= (value >> 24) + 830UL;
	value ^= (value >> 21) + 1894UL;
	value ^= (value >> 10) + 2164UL;
	value ^= (value >> 2) + 818UL;
	value += (value >> 2) + 2381UL;
	value ^= (value >> 22) + 2562UL;
	value ^= (value >> 24) + 950UL;
	value += (value >> 2) + 80UL;
	value += (value >> 22) + 1397UL;
	value ^= (value >> 12) + 3586UL;
	value |= (value >> 9) + 762UL;
	value ^= (value >> 11) + 1499UL;
	value += (value >> 13) + 3279UL;
	value ^= (value >> 9) + 3160UL;
	value |= (value >> 16) + 3455UL;
	value |= (value >> 6) + 927UL;
	value += (value >> 23) + 481UL;
	value += (value >> 4) + 3409UL;
	value |= (value >> 16) + 3590UL;
	value += (value >> 20) + 3111UL;
	value ^= (value >> 20) + 237UL;
	value |= (value >> 24) + 1071UL;
	value ^= (value >> 16) + 926UL;
	value ^= (value >> 15) + 377UL;
	value += (value >> 9) + 2575UL;
	value += (value >> 23) + 1835UL;
	value |= (value >> 11) + 781UL;
	value ^= (value >> 22) + 2037UL;
	value ^= (value >> 12) + 3153UL;
	value += (value >> 18) + 448UL;
	value += (value >> 21) + 1286UL;
	value |= (value >> 16) + 4062UL;
	value += (value >> 3) + 4028UL;
	value ^= (value >> 8) + 2711UL;
	value ^= (value >> 2) + 1825UL;
	value |= (value >> 21) + 3102UL;
	value ^= (value >> 8) + 646UL;
	value ^= (value >> 15) + 3671UL;
	value += (value >> 16) + 3663UL;
	value ^= (value >> 4) + 4075UL;
	value |= (value >> 21) + 146UL;
	value += (value >> 13) + 3378UL;
	value += (value >> 18) + 2UL;
	value += (value >> 20) + 2496UL;
	value |= (value >> 18) + 1695UL;
	value |= (value >> 22) + 3738UL;
	value ^= (value >> 12) + 445UL;
	value += (value >> 15) + 2720UL;
	value |= (value >> 20) + 3876UL;
	value |= (value >> 22) + 2977UL;
	value |= (value >> 15) + 935UL;
	value += (value >> 22) + 1817UL;
	value += (value >> 11) + 2910UL;
	value |= (value >> 10) + 3063UL;
	value |= (value >> 4) + 376UL;
	value += (value >> 16) + 1151UL;
	value |= (value >> 24) + 3353UL;
	value += (value >> 9) + 1605UL;
	value += (value >> 4) + 3219UL;
	value += (value >> 15) + 1562UL;
	value |= (value >> 11) + 883UL;
	value ^= (value >> 2) + 1010UL;
	value ^= (value >> 15) + 1103UL;
	value ^= (value >> 1) + 398UL;
	value |= (value >> 14) + 3957UL;
	value |= (value >> 6) + 1423UL;
	__qodo_probe_fm10k_debugfs_stats[slot % ARRAY_SIZE(__qodo_probe_fm10k_debugfs_stats)] = value;
	return value & 0x7fffffff;
}
