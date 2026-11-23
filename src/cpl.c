/*
 * SPDX-License-Identifier: Apache-2.0
 * SPDX-FileCopyrightText: 2026 Tenstorrent USA, Inc.
 */

#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <zephyr/devicetree.h>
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
 * Default CPL cluster fuse value. Enable core 0 only, as VID 0, with 24 of the
 * shared cache ways. This will be updated once there is a platform type.
 */
#define CPL_CLUSTER_FUSE_DEFAULT 0x1003f
#define CPL_RESET_VECTOR_DEFAULT 0x10000 /* Default reset vector of the Ascalon cores */

#define MAX_FREQUENCY_MHZ 1380 /* Maximum pstate frequency */

BUILD_ASSERT(CPL_INIT_TABLE_OFFSET + sizeof(struct fw_table_init) <= CPL_FUSE_CONFIG_TABLE_OFFSET);
BUILD_ASSERT(CPL_FUSE_CONFIG_TABLE_OFFSET + sizeof(struct fw_table_fuse_config) <=
	     DT_REG_SIZE(CPL_SRAM_NODE));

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

void cpl_init_fuse(void)
{
	struct fw_table_fuse_config *fuse = (struct fw_table_fuse_config *)get_fuse_config();

	fuse->cluster_fuse.val = CPL_CLUSTER_FUSE_DEFAULT;
	fuse->core_reset_addr = CPL_RESET_VECTOR_DEFAULT;

	printf("CPL: cluster fuse 0x%016" PRIx64 "\n", (uint64_t)fuse->cluster_fuse.val);
	printf("CPL: Ascalon reset vector 0x%" PRIx64 "\n", fuse->core_reset_addr);
}
