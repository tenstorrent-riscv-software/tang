/*
 * SPDX-License-Identifier: Apache-2.0
 * SPDX-FileCopyrightText: 2026 Tenstorrent USA, Inc.
 */

#include <zephyr/kernel.h>
#include <zephyr/linker/section_tags.h>
#include <zephyr/platform/hooks.h>
#include <zephyr/sys/poweroff.h>
#include <zephyr/sys/sys_io.h>

#include <hilt_boot_info.h>

#include "soc.h"

/* Written by the reset vector before .bss is cleared, so it can't live there */
uintptr_t atlantis_rcpu_boot_arg __noinit;

/*
 * The bootloader sets up the clocks, so only it knows the rate of the machine
 * timer. Without a boot info the rate Tang was built with stays in use.
 */
void soc_early_init_hook(void)
{
    /* The kernel's timer rate, a variable with TIMER_READS_ITS_FREQUENCY_AT_RUNTIME */
    extern unsigned int z_clock_hw_cycles_per_sec;
    struct boot_info info;

    if (boot_info_read(&info) != 0) {
        return;
    }

    if (info.mtimer_frequency != 0) {
        z_clock_hw_cycles_per_sec = info.mtimer_frequency;
    }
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
