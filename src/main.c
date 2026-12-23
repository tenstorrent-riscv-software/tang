/*
 * SPDX-License-Identifier: Apache-2.0
 * SPDX-FileCopyrightText: 2026 Tenstorrent USA, Inc.
 */

#include <stdio.h>
#include <zephyr/kernel.h>

#include "asc_interrupts.h"
#include "cpl.h"

extern const char g_build_banner[];

int main(void)
{
	printf("%s", g_build_banner);
	printf("Tang runtime: %s\n", CONFIG_BOARD_TARGET);

	cpl_init_pstate();
	cpl_init_pll();
	cpl_init_fuse();

	cpl_disable_nmi();
	asc_interrupts_init();

	if (cpl_start()) {
		printf("CPL did not complete its boot config\n");
	}

	return 0;
}
