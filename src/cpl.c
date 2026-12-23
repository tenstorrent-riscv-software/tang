/*
 * SPDX-License-Identifier: Apache-2.0
 * SPDX-FileCopyrightText: 2026 Tenstorrent USA, Inc.
 */

#include <boot_info.h>
#include <errno.h>
#include <inttypes.h>
#include <soc.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <zephyr/devicetree.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/sys_io.h>
#include <zephyr/sys/util.h>
#include <zephyr/toolchain.h>

#include "cpl.h"
#include "fw_tables.h"

/*
 * The CPL SRAM as the RCPU sees it. It holds the CPL firmware, which keeps its
 * tables at fixed offsets for the init_table and fuse_config_table.
 */
#define CPL_SRAM_NODE                DT_NODELABEL(cpl_sram)
#define CPL_SRAM_BASE                DT_REG_ADDR(CPL_SRAM_NODE)
#define CPL_INIT_TABLE_OFFSET        0x8000
#define CPL_FUSE_CONFIG_TABLE_OFFSET 0x9000

/*
 * Default CPL cluster fuse values, used unless the boot info has one. Each
 * enabled core n has VID n. Both use 24 of the shared cache ways and enable
 * all the debug bits.
 */
#define CPL_CLUSTER_FUSE_DEFAULT 0x003ffdb97531003fULL /* cores 0 to 7 */
#define CPL_CLUSTER_FUSE_HAPS    0x003f00000001003fULL /* core 0 only */
#define CPL_RESET_VECTOR_DEFAULT 0x10000 /* Default reset vector of the Ascalon cores */

#define MAX_FREQUENCY_MHZ 1380 /* Maximum pstate frequency */

BUILD_ASSERT(CPL_INIT_TABLE_OFFSET + sizeof(struct fw_table_init) <= CPL_FUSE_CONFIG_TABLE_OFFSET);
BUILD_ASSERT(CPL_FUSE_CONFIG_TABLE_OFFSET + sizeof(struct fw_table_fuse_config) <=
	     DT_REG_SIZE(CPL_SRAM_NODE));

#define CPL_EXT_REG_BASE              (ATLANTIS_CPL_MMR_BASE + 0x10000)
#define CPL_EXT_RST_CTRL              (CPL_EXT_REG_BASE + 0x20) /* 64 bits */
#define CPL_EXT_RST_CTRL_HI           (CPL_EXT_RST_CTRL + 4)
#define CPL_EXT_RST_CTRL_CORE_N(core) BIT(core)
#define CPL_EXT_RST_CTRL_UNCORE_N     BIT(8)

#define CPL_RSTCTRL_BASE                 (ATLANTIS_CPL_MMR_BASE + 0x2000)
#define CPL_RSTCTRL_NO_FETCH             (CPL_RSTCTRL_BASE + 0xc)
#define CPL_RSTCTRL_NO_FETCH_CONFIG_DONE BIT(31) /* CPL has completed boot config */
#define CPL_RSTCTRL_NO_FETCH_CORE_GO     BIT(27) /* tell the CPL to start the cores */

#define CPL_CONFIG_DONE_TIMEOUT_US (5 * USEC_PER_SEC)

/* CPL PLL block: the RCPU asks the CPL firmware for a pstate change through it. */
#define CPL_PLL_BASE                     (ATLANTIS_CPL_MMR_BASE + 0x3000)
#define CPL_PLL_INTERRUPTS               (CPL_PLL_BASE + 0xc)
#define CPL_PLL_INTERRUPTS_EXT_DFS_DONE  BIT(6)
#define CPL_PLL_INTERRUPTS_EXT_DFS_ABORT BIT(7)
#define CPL_PLL_EXT_CTRL                 (CPL_PLL_BASE + 0x24)
#define CPL_PLL_EXT_CTRL_DFS_REQ         BIT(0)
#define CPL_PLL_EXT_CTRL_PSTATE_MASK     GENMASK(4, 1)

#define CPL_DFS_TIMEOUT_US (3 * USEC_PER_SEC)

#define CPL_MAX_CORES 8

/* Shared cache registers: one 4 KiB slice for each core. */
#define ASC_SC_BASE             (ATLANTIS_CPL_MMR_BASE + 0xa0000)
#define ASC_SC_SLICE_BASE(core) (ASC_SC_BASE + (core) * 0x1000)

#define ASC_SC_CSR_1FA(core)               (ASC_SC_SLICE_BASE(core) + 0xfd0) /* 64 bits */
#define ASC_SC_CSR_1FA_HI(core)            (ASC_SC_CSR_1FA(core) + 4)
#define ASC_SC_CSR_1FA_HI_IO_COHERENCY_DIS BIT(0)

/* Ascalon control block: four registers of NMI source enables for each core. */
#define ASC_CTRL_CORE_NMI_EN(core, n) (ATLANTIS_ASC_CTRL_BASE + 0x100 + (core) * 0x10 + (n) * 0x4)
#define ASC_CTRL_NUM_CORE_NMI_EN      4

/* Core enable bits of the cluster fuse configuration: one every 4 bits. */
#define CPL_CLUSTER_FUSE_CORE_ENABLE(core) BIT64(16 + 4 * (core))

/*
 * The CPL firmware's accessors for its tables, declared in fw_tables.h. Here
 * they return where the RCPU sees those tables.
 */
const struct fw_table_init *get_init(void)
{
	return (const struct fw_table_init *)(CPL_SRAM_BASE + CPL_INIT_TABLE_OFFSET);
}

const struct fw_table_fuse_config *get_fuse_config(void)
{
	return (const struct fw_table_fuse_config *)(CPL_SRAM_BASE + CPL_FUSE_CONFIG_TABLE_OFFSET);
}

/*
 * The pstate struct contains all information in the ACPI Performance
 * Supported States (PSS). Currently only the frequency_mhz field is used.
 * There is no power scaling. CPL firmware uses the convention of setting
 * .control and .status to the index. Follow the same convention here.
 */
static const struct pstate atlantis_pstate_table[] = {
	[PSTATE_TJSHUTDOWN] =
		{
			.frequency_mhz = 500,
			.control = PSTATE_TJSHUTDOWN,
			.status = PSTATE_TJSHUTDOWN,
		},
	[PSTATE_P0] =
		{
			/* Boot state */
			.frequency_mhz = 800,
			.control = PSTATE_P0,
			.status = PSTATE_P0,
		},
	[PSTATE_P1] =
		{
			.frequency_mhz = 1000,
			.control = PSTATE_P1,
			.status = PSTATE_P1,
		},
	[PSTATE_P2] =
		{
			.frequency_mhz = 1200,
			.control = PSTATE_P2,
			.status = PSTATE_P2,
		},
	[PSTATE_P3] =
		{
			.frequency_mhz = 1380,
			.control = PSTATE_P3,
			.status = PSTATE_P3,
		},
};

BUILD_ASSERT(ARRAY_SIZE(atlantis_pstate_table) <= MAX_PSTATES);

/*
 * The pll_parameters_0 value is directly written to the pll_parameters register
 * The encoding of the pll_parameters0 register is:
 * ref_div [7:2], post_div1 [10:8], post_div2 [13:11], fb_div [25:14]
 */
#define PLL_PARAMETERS_0(ref_div, post_div1, post_div2, fb_div)                                    \
	(((ref_div) << 2) | ((post_div1) << 8) | ((post_div2) << 11) | ((fb_div) << 14))

/* PLL settings for each entry of atlantis_pstate_table, from a 100 MHz input. */
static const struct pstate_pll_parameters atlantis_pll_params[] = {
	[PSTATE_TJSHUTDOWN] =
		{
			/* 500 MHz = 100 MHz * 20 / (1 * 2 * 2) */
			.valid.pll_parameters_0_valid = 1,
			.value.pll_parameters_0 = PLL_PARAMETERS_0(1, 2, 2, 20),
		},
	[PSTATE_P0] =
		{
			/* 800 MHz = 100 MHz * 16 / (1 * 2 * 1) */
			.valid.pll_parameters_0_valid = 1,
			.value.pll_parameters_0 = PLL_PARAMETERS_0(1, 2, 1, 16),
		},
	[PSTATE_P1] =
		{
			/* 1000 MHz = 100 MHz * 20 / (1 * 2 * 1) */
			.valid.pll_parameters_0_valid = 1,
			.value.pll_parameters_0 = PLL_PARAMETERS_0(1, 2, 1, 20),
		},
	[PSTATE_P2] =
		{
			/* 1200 MHz = 100 MHz * 24 / (1 * 2 * 1) */
			.valid.pll_parameters_0_valid = 1,
			.value.pll_parameters_0 = PLL_PARAMETERS_0(1, 2, 1, 24),
		},
	[PSTATE_P3] =
		{
			/* 1380 MHz = 100 MHz * 69 / (5 * 1 * 1) */
			.valid.pll_parameters_0_valid = 1,
			.value.pll_parameters_0 = PLL_PARAMETERS_0(5, 1, 1, 69),
		},
};

BUILD_ASSERT(ARRAY_SIZE(atlantis_pll_params) == ARRAY_SIZE(atlantis_pstate_table));

/* The tables are const to the CPL firmware; the RCPU is what fills them. */
void cpl_init_pstate(void)
{
	/* The tables are const to the CPL firmware; the RCPU is what fills them. */
	struct fw_table_init *init = (struct fw_table_init *)get_init();

	memcpy(init->pstate_table, atlantis_pstate_table, sizeof(atlantis_pstate_table));
	init->pstate_count = ARRAY_SIZE(atlantis_pstate_table);
	init->highest_frequency_mhz = MAX_FREQUENCY_MHZ;

	printf("CPL: %u pstates, %u to %u MHz\n", (unsigned int)ARRAY_SIZE(atlantis_pstate_table),
	       (unsigned int)atlantis_pstate_table[0].frequency_mhz, MAX_FREQUENCY_MHZ);
}

void cpl_init_pll(void)
{
	struct fw_table_init *init = (struct fw_table_init *)get_init();

	memcpy(init->pll_params, atlantis_pll_params, sizeof(atlantis_pll_params));

	printf("CPL: PLL parameters for %u pstates\n",
	       (unsigned int)ARRAY_SIZE(atlantis_pll_params));
}

/*
 * The cluster fuse value given to the CPL: the default for the platform in the
 * boot info, unless the boot info has a value of its own. Set by cpl_init_fuse().
 */
static uint64_t cpl_cluster_fuse = CPL_CLUSTER_FUSE_DEFAULT;

void cpl_init_fuse(void)
{
	struct fw_table_fuse_config *fuse = (struct fw_table_fuse_config *)get_fuse_config();
	uint64_t reset_vector = CPL_RESET_VECTOR_DEFAULT;
	struct boot_info info;

	/* Override the default cluster fuse and reset vector if set in the * boot_info */
	(void)boot_info_read(&info);
	if (info.platform == PLATFORM_HAPS_BOOT || info.platform == PLATFORM_HAPS_PCIE) {
		cpl_cluster_fuse = CPL_CLUSTER_FUSE_HAPS;
	}
	if (boot_info_flag_set(&info, BOOT_INFO_FLAGS_CPL_CLUSTER_FUSE)) {
		cpl_cluster_fuse = info.cpl_cluster_fuse;
	}
	if (boot_info_flag_set(&info, BOOT_INFO_FLAGS_CPL_RESET_VECTOR)) {
		reset_vector = info.cpl_reset_vector;
	}

	fuse->cluster_fuse.val = cpl_cluster_fuse;
	fuse->core_reset_addr = reset_vector;

	printf("CPL: cluster fuse 0x%016" PRIx64 "\n", (uint64_t)fuse->cluster_fuse.val);
	printf("CPL: Ascalon reset vector 0x%" PRIx64 "\n", fuse->core_reset_addr);
}

/* Whether a core is enabled in the cluster fuse value given to the CPL. */
static bool cpl_core_enabled(int core)
{
	return (cpl_cluster_fuse & CPL_CLUSTER_FUSE_CORE_ENABLE(core)) != 0;
}

/*
 * Enable IO coherency in the shared cache slice of each Ascalon core enabled
 * in the fuse configuration. To be done once the CPL has finished its
 * boot config.
 */
static void cpl_enable_io_coherency(void)
{
	for (int core = 0; core < CPL_MAX_CORES; core++) {
		uint32_t lo, hi;

		if (!cpl_core_enabled(core)) {
			continue;
		}

		/*
		 * The register is 64 bits wide and is written whole: the low word
		 * is written back as read.
		 */
		lo = sys_read32(ASC_SC_CSR_1FA(core));
		hi = sys_read32(ASC_SC_CSR_1FA_HI(core));
		sys_write32(lo, ASC_SC_CSR_1FA(core));
		sys_write32(hi & ~ASC_SC_CSR_1FA_HI_IO_COHERENCY_DIS, ASC_SC_CSR_1FA_HI(core));
	}

	printf("CPL: IO coherency enabled\n");
}

void cpl_disable_nmi(void)
{
	for (int core = 0; core < CPL_MAX_CORES; core++) {
		if (!cpl_core_enabled(core)) {
			continue;
		}
		for (int n = 0; n < ASC_CTRL_NUM_CORE_NMI_EN; n++) {
			sys_write32(0, ASC_CTRL_CORE_NMI_EN(core, n));
		}
	}

	printf("CPL: Ascalon NMIs disabled\n");
}

/*
 * Flush the RCPU's data cache, which the mask ROM enables if OTP asks for it.
 * On this core fence.i writes all dirty data cache lines back.
 */
static void rcpu_dcache_flush(void)
{
	__asm__ volatile("fence.i");
}

int cpl_set_pstate(unsigned int pstate)
{
	const uint32_t finished =
		CPL_PLL_INTERRUPTS_EXT_DFS_DONE | CPL_PLL_INTERRUPTS_EXT_DFS_ABORT;
	uint32_t ctrl, status;
	int rc = 0;

	if (pstate >= ARRAY_SIZE(atlantis_pstate_table)) {
		return -EINVAL;
	}

	/* Set the pstate, then raise the request: the CPL firmware takes it from here. */
	ctrl = sys_read32(CPL_PLL_EXT_CTRL) & ~CPL_PLL_EXT_CTRL_PSTATE_MASK;
	ctrl |= FIELD_PREP(CPL_PLL_EXT_CTRL_PSTATE_MASK, pstate);
	sys_write32(ctrl, CPL_PLL_EXT_CTRL);
	sys_write32(ctrl | CPL_PLL_EXT_CTRL_DFS_REQ, CPL_PLL_EXT_CTRL);

	if (!WAIT_FOR(sys_read32(CPL_PLL_INTERRUPTS) & finished, CPL_DFS_TIMEOUT_US, k_msleep(1))) {
		printf("CPL: timed out waiting for the pstate change\n");
		rc = -ETIMEDOUT;
	}

	status = sys_read32(CPL_PLL_INTERRUPTS);
	if (!rc && !(status & CPL_PLL_INTERRUPTS_EXT_DFS_DONE)) {
		printf("CPL: pstate change aborted\n");
		rc = -EIO;
	}

	/* Drop the request and clear its result, ready for the next one. */
	sys_write32(ctrl, CPL_PLL_EXT_CTRL);
	sys_write32(sys_read32(CPL_PLL_INTERRUPTS) & ~finished, CPL_PLL_INTERRUPTS);

	if (!rc) {
		printf("CPL: pstate %u, %u MHz\n", pstate,
		       (unsigned int)atlantis_pstate_table[pstate].frequency_mhz);
	}
	return rc;
}

int cpl_start(void)
{
	uint32_t rst_ctrl, rst_ctrl_hi;
	struct boot_info info;

	/* Ensure CPL tables are written back to CPL SRAM before starting the CPL */
	rcpu_dcache_flush();

	/*
	 * Release the reset for the CPL (uncore) and all Ascalon harts enabled by
	 * the efuse mask. The register is 64 bits wide but the core reset bits are
	 * all in the lower word.
	 */
	rst_ctrl = sys_read32(CPL_EXT_RST_CTRL);
	rst_ctrl_hi = sys_read32(CPL_EXT_RST_CTRL_HI);
	for (int core = 0; core < CPL_MAX_CORES; core++) {
		if (cpl_core_enabled(core)) {
			rst_ctrl |= CPL_EXT_RST_CTRL_CORE_N(core);
		}
	}
	rst_ctrl |= CPL_EXT_RST_CTRL_UNCORE_N;
	sys_write32(rst_ctrl, CPL_EXT_RST_CTRL);
	sys_write32(rst_ctrl_hi, CPL_EXT_RST_CTRL_HI);
	printf("CPL: resets released, ext_rst_ctrl 0x%08" PRIx32 "\n", rst_ctrl);

	/* The CPL firmware now runs: wait for it to finish its boot config. */
	if (!WAIT_FOR(sys_read32(CPL_RSTCTRL_NO_FETCH) & CPL_RSTCTRL_NO_FETCH_CONFIG_DONE,
		      CPL_CONFIG_DONE_TIMEOUT_US, k_msleep(1))) {
		printf("CPL: timed out waiting for config done\n");
		return -ETIMEDOUT;
	}
	printf("CPL: config done\n");

	/*
	 * The cores start at the boot pstate, 800MHz. Raise them to full speed,
	 * 1380MHz, unless the boot options say to leave them there.
	 */
	(void)boot_info_read(&info);
	if (boot_info_option_set(&info, BOOT_OPTIONS_ASC_BOOT_PSTATE)) {
		printf("CPL: left at the boot pstate, %u MHz\n",
		       (unsigned int)atlantis_pstate_table[PSTATE_P0].frequency_mhz);
	} else if (cpl_set_pstate(PSTATE_P3)) {
		printf("CPL: staying at the boot pstate\n");
	}

	cpl_enable_io_coherency();

	/* Tell the CPL to let Ascalon cores go */
	sys_write32(sys_read32(CPL_RSTCTRL_NO_FETCH) | CPL_RSTCTRL_NO_FETCH_CORE_GO,
		    CPL_RSTCTRL_NO_FETCH);
	printf("CPL: Ascalon cores released\n");
	return 0;
}
