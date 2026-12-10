/*
 * SPDX-License-Identifier: Apache-2.0
 * SPDX-FileCopyrightText: 2026 Tenstorrent USA, Inc.
 *
 * The boot info from the bootloader (hilt_boot_info.h). HILT passes its
 * address in a1, which the reset vector saves. It is in HILT's part of the
 * RCPU SRAM, so readers get a copy and nothing depends on HILT's memory.
 */

#include <errno.h>
#include <hilt_boot_info.h>
#include <stddef.h>
#include <string.h>
#include <zephyr/sys/util.h>

#include "soc.h"

/* The least a version 1 boot info holds: every member Tang reads */
#define BOOT_INFO_MIN_SIZE \
    (offsetof(struct boot_info, cpl_reset_vector) + sizeof(uint64_t))

int boot_info_read(struct boot_info *info)
{
    uintptr_t addr = atlantis_rcpu_boot_arg;
    const struct boot_info *src = (const struct boot_info *)addr;

    /* On failure the caller gets no optional member and no option */
    memset(info, 0, sizeof(*info));

    if (addr == 0) {
        return -ENOENT;
    }
    if ((addr & 7) != 0 || addr < ATLANTIS_SMN_SRAM_BASE ||
        addr > ATLANTIS_SMN_SRAM_BASE + ATLANTIS_SMN_SRAM_SIZE - sizeof(*info)) {
        return -EFAULT;
    }
    if (src->magic != BOOT_INFO_MAGIC) {
        return -EINVAL;
    }
    if (src->version != BOOT_INFO_VERSION) {
        return -ENOTSUP;
    }
    if (src->size < BOOT_INFO_MIN_SIZE) {
        return -EMSGSIZE;
    }

    /* A newer HILT may pass more than Tang knows about: take what it knows */
    memcpy(info, src, MIN(src->size, sizeof(*info)));
    info->size = MIN(src->size, sizeof(*info));
    return 0;
}
