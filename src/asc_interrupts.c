/*
 * SPDX-License-Identifier: Apache-2.0
 * SPDX-FileCopyrightText: 2026 Tenstorrent USA, Inc.
 */

#include <soc.h>
#include <stdio.h>
#include <zephyr/irq.h>
#include <zephyr/sys/util.h>

#include "asc_interrupts.h"

/* CLIC trigger type for IRQ_CONNECT */
#define CLIC_TRIGGER_EDGE_RISING 1

static void asc_ndm_reset_isr(const void *arg)
{
	ARG_UNUSED(arg);

	printf("ASC: NDM reset requested, warm resetting\n");
	/* An NDM reset resets everything but the debug module */
	soc_global_soft_reset(ATLANTIS_ASC_HOLD_DEBUG);
}

void asc_interrupts_init(void)
{
	IRQ_CONNECT(ATLANTIS_RCPU_IRQ_ASC_NDM_RESET, 1, asc_ndm_reset_isr, NULL,
		    CLIC_TRIGGER_EDGE_RISING);
	irq_enable(ATLANTIS_RCPU_IRQ_ASC_NDM_RESET);
}
