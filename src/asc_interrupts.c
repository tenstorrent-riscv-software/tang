/*
 * SPDX-License-Identifier: Apache-2.0
 * SPDX-FileCopyrightText: 2026 Tenstorrent USA, Inc.
 */

#include <soc.h>
#include <stdio.h>
#include <zephyr/irq.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

#include "asc_interrupts.h"
#include "cpl.h"
#include "fw_tables.h"

/* CLIC trigger type for IRQ_CONNECT */
#define CLIC_TRIGGER_EDGE_RISING 1

static void asc_ndm_reset_isr(const void *arg)
{
	ARG_UNUSED(arg);

	printf("ASC: NDM reset requested, warm resetting\n");
	/* An NDM reset resets everything but the debug module */
	soc_global_soft_reset(ATLANTIS_ASC_HOLD_DEBUG);
}

/*
 * Drop the Ascalon cluster to the TJ shutdown pstate, 500 MHz. This waits for
 * the CPL, so it runs from the system work queue, not the interrupt.
 */
static void asc_tj_shutdown_work_handler(struct k_work *work)
{
	ARG_UNUSED(work);

	if (cpl_set_pstate(PSTATE_TJSHUTDOWN)) {
		printf("ASC: failed to drop to the TJ shutdown pstate\n");
	}
	/* TODO: ask the BMC to power the board off */
}

static K_WORK_DEFINE(asc_tj_shutdown_work, asc_tj_shutdown_work_handler);

static void asc_tj_shutdown_isr(const void *arg)
{
	ARG_UNUSED(arg);

	printf("ASC: TJ max reached, dropping to the TJ shutdown pstate\n");
	k_work_submit(&asc_tj_shutdown_work);
}

void asc_interrupts_init(void)
{
	IRQ_CONNECT(ATLANTIS_RCPU_IRQ_ASC_NDM_RESET, 1, asc_ndm_reset_isr, NULL,
		    CLIC_TRIGGER_EDGE_RISING);
	irq_enable(ATLANTIS_RCPU_IRQ_ASC_NDM_RESET);

	IRQ_CONNECT(ATLANTIS_RCPU_IRQ_ASC_TJ_SHUTDOWN, 1, asc_tj_shutdown_isr, NULL,
		    CLIC_TRIGGER_EDGE_RISING);
	irq_enable(ATLANTIS_RCPU_IRQ_ASC_TJ_SHUTDOWN);
}
