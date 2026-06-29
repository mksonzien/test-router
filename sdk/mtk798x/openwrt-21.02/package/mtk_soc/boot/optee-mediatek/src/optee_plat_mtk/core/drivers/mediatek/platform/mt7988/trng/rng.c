/*
 * Copyright (c) 2022, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <assert.h>
#include <config.h>
#include <kernel/dt.h>
#include <kernel/panic.h>
#include <kernel/delay_arch.h>
#include <kernel/thread_arch.h>
#include <kernel/spinlock.h>
#include <libfdt.h>
#include <mm/core_memprot.h>
#include <platform_config.h>
#include <rng_support.h>
#include <stdbool.h>
#include <string.h>
#include <util.h>
#include <trace.h>
#include <io.h>

#include "rng.h"

struct mtk_rng {
	struct io_pa_va base;
	struct io_pa_va infracfg_ao_base;
	size_t size;
	size_t infracfg_ao_size;
	unsigned int rng_lock;
};

static struct mtk_rng mtk_rng = {
	.base = { .pa = TRNG_BASE },
	.size = TRNG_REG_SIZE,
	.infracfg_ao_base = { .pa = INFRACFG_AO_BASE },
	.infracfg_ao_size = INFRACFG_AO_REG_SIZE,
};

static const char *infracfg_ao_match_table = {
	"mediatek,mt7988-infracfg"
};

static uint32_t may_spin_lock(unsigned int* lock)
{
	if (!lock || !cpu_mmu_enabled())
		return 0;
	return cpu_spin_lock_xsave(lock);
}

static void may_spin_unlock(unsigned int* lock, uint32_t exceptions)
{
	if (!lock || !cpu_mmu_enabled())
		return ;
	cpu_spin_unlock_xrestore(lock, exceptions);
}

static void plat_trng_external_swrst(void)
{
	vaddr_t rng_base = io_pa_or_va(&mtk_rng.base, mtk_rng.size);
	vaddr_t infracfg_ao_base = io_pa_or_va(&mtk_rng.infracfg_ao_base,
					       mtk_rng.infracfg_ao_size);

	if (!rng_base || !infracfg_ao_base)
		return;

	/* reset whole rng module */
	io_setbits32(infracfg_ao_base + TRNG_SWRST_SET_REG, RNG_SWRST_B);
	io_setbits32(infracfg_ao_base + TRNG_SWRST_CLR_REG, RNG_SWRST_B);

	/* disable irq */
	io_clrbits32(rng_base + RNG_IRQ_CFG, IRQ_EN);

	/* set default cutoff value */
	io_write32(rng_base + RNG_HTEST, RNG_DEFAULT_CUTOFF);

	/* enable rng */
	io_setbits32(rng_base + RNG_EN, DRBG_EN | NRBG_EN);
}

static TEE_Result plat_trng_prng(uint32_t *rand)
{
	uint64_t time = timeout_init_us(MTK_TIMEOUT_POLL);
	uint32_t retry_times = 0;
	vaddr_t rng_base = io_pa_or_va(&mtk_rng.base, mtk_rng.size);

	if (!rng_base)
		return TEE_ERROR_GENERIC;

	if (rand == NULL)
		return TEE_ERROR_CORRUPT_OBJECT;

	/* get random number form hwrng */
	io_clrbits32(rng_base + RNG_IRQ_CFG, IRQ_EN);

	io_write32(rng_base + RNG_HTEST, RNG_DEFAULT_CUTOFF);
	/* enable rng module */
	io_setbits32(rng_base + RNG_EN, (DRBG_EN | NRBG_EN));

	while (!(io_read32(rng_base + RNG_STATUS) & DRBG_VALID)) {
		if (io_read32(rng_base + RNG_STATUS) & RNG_ERROR) {
			io_clrbits32(rng_base + RNG_EN, (DRBG_EN | NRBG_EN));

			io_clrbits32(rng_base + RNG_SWRST, SWRST_B);
			io_setbits32(rng_base + RNG_SWRST, SWRST_B);

			io_setbits32(rng_base + RNG_EN, (DRBG_EN | NRBG_EN));
		}

		if (timeout_elapsed(time)) {
			plat_trng_external_swrst();
			time = timeout_init_us(MTK_TIMEOUT_POLL);
			retry_times++;
		}

		if (retry_times > MTK_RETRY_CNT) {
			EMSG("%s: trng NOT ready\n", __func__);
			return -TEE_ERROR_CORRUPT_OBJECT;
		}
	}

	*rand = io_read32(rng_base + RNG_OUT);

	return TEE_SUCCESS;
}

/*
 * plat_get_rnd - get 32-bit random number data which is used from kernel
 * output - val: output buffer contains 32-bit rnd
 */
TEE_Result plat_get_rnd(uint32_t *val)
{
	uint32_t ret = TEE_SUCCESS;
	uint32_t exceptions = 0;

	if (!val)
		return TEE_ERROR_OUT_OF_MEMORY;

	exceptions = may_spin_lock(&mtk_rng.rng_lock);
	ret = plat_trng_prng(val);
	may_spin_unlock(&mtk_rng.rng_lock, exceptions);

	return ret;
}

TEE_Result hw_get_random_bytes(void *buf, size_t blen)
{
	size_t size = blen;
	unsigned int *ptr = (unsigned int*)buf;
	uint32_t val;

	while(size > 0 && plat_get_rnd(&val) == TEE_SUCCESS) {
		if(size <= sizeof(uint32_t)) {
			memcpy(ptr, &val, size);
			size = 0;
			ptr = NULL;
		} else {
			memcpy(ptr, &val, sizeof(uint32_t));
			size -= sizeof(uint32_t);
			ptr++;
		}
	}

	if(size != 0) {
		ptr = NULL;
		return TEE_ERROR_CORRUPT_OBJECT;
	} else {
		return TEE_SUCCESS;
	}
}

static TEE_Result mtk_rng_probe(const void *fdt, int node,
				const __unused void *compat_data)
{
	int ret = 0;
	int infracfg_ao_node = 0;

	ret = dt_map_dev(fdt, node, &mtk_rng.base.va, &mtk_rng.size, DT_MAP_AUTO);
	if (ret < 0) {
		EMSG("dt_map_dev failed: %d", ret);
		return TEE_ERROR_GENERIC;
	}

	infracfg_ao_node = fdt_node_offset_by_compatible(fdt, -1,
							 infracfg_ao_match_table);
	if (infracfg_ao_node < 0) {
		EMSG("Cannot find node in FDT: %d", infracfg_ao_node);
		return TEE_ERROR_ITEM_NOT_FOUND;
	}

	ret = dt_map_dev(fdt, infracfg_ao_node, &mtk_rng.infracfg_ao_base.va,
			 &mtk_rng.infracfg_ao_size, DT_MAP_AUTO);
	if (ret < 0) {
		EMSG("dt_map_dev failed: %d", ret);
		return TEE_ERROR_GENERIC;
	}

	return TEE_SUCCESS;
}

static const struct dt_device_match rng_match_table[] = {
	{ .compatible = "mediatek,mt7988-rng", },
	{ }
};

DEFINE_DT_DRIVER(mtk_rng_dt_driver) = {
	.name = "mtk_rng",
	.match_table = rng_match_table,
	.probe = mtk_rng_probe,
};
