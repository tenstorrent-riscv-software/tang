/*
 * SPDX-License-Identifier: Apache-2.0
 * SPDX-FileCopyrightText: 2026 Tenstorrent USA, Inc.
 */

#include <zephyr/arch/riscv/csr.h>
#include <zephyr/kernel.h>
#include <zephyr/linker/section_tags.h>
#include <zephyr/platform/hooks.h>
#include <zephyr/sys/poweroff.h>
#include <zephyr/sys/reboot.h>
#include <zephyr/sys/sys_io.h>

#include <boot_info.h>

#include "soc.h"

/*
 * The spec asks for the Ascalon holds to be set 16 cycles before the reset;
 * wait far longer.
 */
#define ATLANTIS_ASC_HOLD_SETUP_US 1000

/* Written by the reset vector before .bss is cleared, so it can't live there */
uintptr_t atlantis_rcpu_boot_arg __noinit;

void soc_early_init_hook(void)
{
	/* The kernel's timer rate, a variable with TIMER_READS_ITS_FREQUENCY_AT_RUNTIME */
	extern unsigned int z_clock_hw_cycles_per_sec;
	struct boot_info info;

	/*
	 * The bootloader sets up the clocks, so only it knows the rate of the
	 * machine timer. Without a boot info the rate Tang was built with stays
	 * in use.
	 */
	if (!boot_info_read(&info)) {
		if (info.mtimer_frequency != 0) {
			z_clock_hw_cycles_per_sec = info.mtimer_frequency;
		}
	}

	/*
	 * Enable maskable and non-maskable interrupts, maskable interrupts will continue to be
	 * masked in the CLIC.
	 */
	csr_set(ATLANTIS_RCPU_CSR_MNMIE, ATLANTIS_RCPU_MNMIE_ENABLE);
}

FUNC_NORETURN void soc_global_soft_reset(uint32_t asc_holds)
{
	uintptr_t occ = ATLANTIS_PRCM_BASE + ATLANTIS_PRCM_DFD_TOP_ASC_OCC;
	uint32_t val = sys_read32(occ);

	val &= ~ATLANTIS_ASC_HOLD_ALL;
	val |= asc_holds & ATLANTIS_ASC_HOLD_ALL;
	sys_write32(val, occ);

	k_busy_wait(ATLANTIS_ASC_HOLD_SETUP_US);

	sys_reboot(SYS_REBOOT_WARM);
}

void sys_arch_reboot(int type)
{
	ARG_UNUSED(type);

	sys_write32(ATLANTIS_GLOBAL_SOFT_RST_KEY,
		    ATLANTIS_PRCM_BASE + ATLANTIS_PRCM_GLOBAL_SOFT_RST);
	for (;;) {
		__asm__ volatile("wfi");
	}
}

void z_sys_poweroff(void)
{
	/* The RCPU cannot cut its own power; board power is the BMC's. Park. */
	for (;;) {
		__asm__ volatile("wfi");
	}
}
