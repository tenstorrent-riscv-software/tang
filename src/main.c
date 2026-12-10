/*
 * SPDX-License-Identifier: Apache-2.0
 * SPDX-FileCopyrightText: 2026 Tenstorrent USA, Inc.
 */

#include <stdio.h>
#include <zephyr/kernel.h>

#include <hilt_boot_info.h>
#include <soc.h>

extern const char g_build_banner[];

int main(void)
{
    struct boot_info info;
    int rc;

    printf("%s", g_build_banner);

    /* What the previous stage told us about how the system was booted */
    rc = boot_info_read(&info);
    if (rc) {
        printf("No boot info at 0x%08lx (rc=%d), using defaults\n",
               (unsigned long)atlantis_rcpu_boot_arg, rc);
    } else {
        printf("Boot info at 0x%08lx: version %u, %u bytes, flags 0x%x, options 0x%x\n",
               (unsigned long)atlantis_rcpu_boot_arg, (unsigned)info.version,
               (unsigned)info.size, (unsigned)info.flags, (unsigned)info.options);
        printf("  mtimer_frequency %u Hz, lsio_frequency %u Hz\n",
               (unsigned)info.mtimer_frequency, (unsigned)info.lsio_frequency);
    }

    printf("Tang runtime: %s\n", CONFIG_BOARD_TARGET);

    return 0;
}
