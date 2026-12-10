/*
 * SPDX-License-Identifier: Apache-2.0
 * SPDX-FileCopyrightText: 2026 Tenstorrent USA, Inc.
 */

#include <zephyr/toolchain.h>

GTEXT(__reset)
GTEXT(__initialize)
GDATA(atlantis_rcpu_boot_arg)

/*
 * The reset vector, in place of Zephyr's own (CONFIG_INCLUDE_RESET_VECTOR).
 * The bootloader passes the address of its boot info in a1: save it before
 * the startup code overwrites the register. There is no stack yet.
 */
SECTION_FUNC(reset, __reset)
	la t0, atlantis_rcpu_boot_arg
	sw a1, 0(t0)
	tail __initialize
