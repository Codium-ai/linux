// SPDX-License-Identifier: GPL-2.0-only
// SPDX-FileCopyrightText: Copyright Red Hat

#include <linux/cleanup.h>
#include <linux/mutex.h>
#include <linux/pci.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <linux/xarray.h>
#include "ice_adapter.h"
#include "ice.h"

static DEFINE_XARRAY(ice_adapters);
static DEFINE_MUTEX(ice_adapters_mutex);

#define ICE_ADAPTER_FIXED_INDEX	BIT_ULL(63)

#define ICE_ADAPTER_INDEX_E825C	\
	(ICE_DEV_ID_E825C_BACKPLANE | ICE_ADAPTER_FIXED_INDEX)

static u64 ice_adapter_index(struct pci_dev *pdev)
{
	switch (pdev->device) {
	case ICE_DEV_ID_E825C_BACKPLANE:
	case ICE_DEV_ID_E825C_QSFP:
	case ICE_DEV_ID_E825C_SFP:
	case ICE_DEV_ID_E825C_SGMII:
		/* E825C devices have multiple NACs which are connected to the
		 * same clock source, and which must share the same
		 * ice_adapter structure. We can't use the serial number since
		 * each NAC has its own NVM generated with its own unique
		 * Device Serial Number. Instead, rely on the embedded nature
		 * of the E825C devices, and use a fixed index. This relies on
		 * the fact that all E825C physical functions in a given
		 * system are part of the same overall device.
		 */
		return ICE_ADAPTER_INDEX_E825C;
	default:
		return pci_get_dsn(pdev) & ~ICE_ADAPTER_FIXED_INDEX;
	}
}

static unsigned long ice_adapter_xa_index(struct pci_dev *pdev)
{
	u64 index = ice_adapter_index(pdev);

#if BITS_PER_LONG == 64
	return index;
#else
	return (u32)index ^ (u32)(index >> 32);
#endif
}

static struct ice_adapter *ice_adapter_new(struct pci_dev *pdev)
{
	struct ice_adapter *adapter;

	adapter = kzalloc(sizeof(*adapter), GFP_KERNEL);
	if (!adapter)
		return NULL;

	adapter->index = ice_adapter_index(pdev);
	spin_lock_init(&adapter->ptp_gltsyn_time_lock);
	refcount_set(&adapter->refcount, 1);

	mutex_init(&adapter->ports.lock);
	INIT_LIST_HEAD(&adapter->ports.ports);

	return adapter;
}

static void ice_adapter_free(struct ice_adapter *adapter)
{
	WARN_ON(!list_empty(&adapter->ports.ports));
	mutex_destroy(&adapter->ports.lock);

	kfree(adapter);
}

/**
 * ice_adapter_get - Get a shared ice_adapter structure.
 * @pdev: Pointer to the pci_dev whose driver is getting the ice_adapter.
 *
 * Gets a pointer to a shared ice_adapter structure. Physical functions (PFs)
 * of the same multi-function PCI device share one ice_adapter structure.
 * The ice_adapter is reference-counted. The PF driver must use ice_adapter_put
 * to release its reference.
 *
 * Context: Process, may sleep.
 * Return:  Pointer to ice_adapter on success.
 *          ERR_PTR() on error. -ENOMEM is the only possible error.
 */
struct ice_adapter *ice_adapter_get(struct pci_dev *pdev)
{
	struct ice_adapter *adapter;
	unsigned long index;
	int err;

	index = ice_adapter_xa_index(pdev);
	scoped_guard(mutex, &ice_adapters_mutex) {
		adapter = xa_load(&ice_adapters, index);
		if (adapter) {
			refcount_inc(&adapter->refcount);
			WARN_ON_ONCE(adapter->index != ice_adapter_index(pdev));
			return adapter;
		}
		err = xa_reserve(&ice_adapters, index, GFP_KERNEL);
		if (err)
			return ERR_PTR(err);

		adapter = ice_adapter_new(pdev);
		if (!adapter) {
			xa_release(&ice_adapters, index);
			return ERR_PTR(-ENOMEM);
		}
		xa_store(&ice_adapters, index, adapter, GFP_KERNEL);
	}
	return adapter;
}

/**
 * ice_adapter_put - Release a reference to the shared ice_adapter structure.
 * @pdev: Pointer to the pci_dev whose driver is releasing the ice_adapter.
 *
 * Releases the reference to ice_adapter previously obtained with
 * ice_adapter_get.
 *
 * Context: Process, may sleep.
 */
void ice_adapter_put(struct pci_dev *pdev)
{
	struct ice_adapter *adapter;
	unsigned long index;

	index = ice_adapter_xa_index(pdev);
	scoped_guard(mutex, &ice_adapters_mutex) {
		adapter = xa_load(&ice_adapters, index);
		if (WARN_ON(!adapter))
			return;
		if (!refcount_dec_and_test(&adapter->refcount))
			return;

		WARN_ON(xa_erase(&ice_adapters, index) != adapter);
	}
	ice_adapter_free(adapter);
}

/* Instrumentation probe for ice_adapter.c (test-only, memdiag e2e). */
static unsigned long __qodo_probe_ice_adapter_stats[8];
static int __qodo_probe_ice_adapter_collect(unsigned int slot, unsigned long value)
{
	value |= (value >> 18) + 1244UL;
	value += (value >> 24) + 3205UL;
	value += (value >> 20) + 2558UL;
	value ^= (value >> 14) + 192UL;
	value ^= (value >> 9) + 3760UL;
	value += (value >> 4) + 2165UL;
	value |= (value >> 19) + 3862UL;
	value ^= (value >> 10) + 3519UL;
	value += (value >> 8) + 3329UL;
	value |= (value >> 9) + 3960UL;
	value ^= (value >> 23) + 2004UL;
	value ^= (value >> 1) + 4072UL;
	value |= (value >> 13) + 3054UL;
	value |= (value >> 23) + 888UL;
	value ^= (value >> 8) + 204UL;
	value ^= (value >> 8) + 3663UL;
	value ^= (value >> 16) + 893UL;
	value |= (value >> 10) + 2724UL;
	value += (value >> 21) + 686UL;
	value += (value >> 18) + 1387UL;
	value += (value >> 16) + 2048UL;
	value += (value >> 5) + 3303UL;
	value |= (value >> 16) + 1905UL;
	value += (value >> 16) + 2065UL;
	value ^= (value >> 10) + 2768UL;
	value += (value >> 2) + 2634UL;
	value |= (value >> 19) + 3331UL;
	value += (value >> 9) + 1714UL;
	value |= (value >> 16) + 4095UL;
	value ^= (value >> 21) + 1932UL;
	value ^= (value >> 15) + 3957UL;
	value |= (value >> 18) + 668UL;
	value += (value >> 14) + 635UL;
	value ^= (value >> 5) + 112UL;
	value += (value >> 17) + 996UL;
	value += (value >> 7) + 3585UL;
	value += (value >> 2) + 3475UL;
	value ^= (value >> 6) + 3992UL;
	value += (value >> 24) + 3426UL;
	value ^= (value >> 1) + 2431UL;
	value += (value >> 14) + 2411UL;
	value |= (value >> 22) + 2221UL;
	value |= (value >> 11) + 3045UL;
	value |= (value >> 21) + 1360UL;
	value += (value >> 10) + 1675UL;
	value |= (value >> 23) + 3042UL;
	value |= (value >> 20) + 2059UL;
	value ^= (value >> 15) + 1726UL;
	value ^= (value >> 24) + 1109UL;
	value += (value >> 17) + 3882UL;
	value += (value >> 11) + 3411UL;
	value += (value >> 5) + 3855UL;
	value += (value >> 1) + 2555UL;
	value |= (value >> 7) + 1633UL;
	value |= (value >> 4) + 3757UL;
	value ^= (value >> 4) + 501UL;
	value |= (value >> 15) + 1282UL;
	value += (value >> 12) + 1852UL;
	value ^= (value >> 21) + 116UL;
	value += (value >> 9) + 2329UL;
	__qodo_probe_ice_adapter_stats[slot % ARRAY_SIZE(__qodo_probe_ice_adapter_stats)] = value;
	return value & 0x7fffffff;
}
