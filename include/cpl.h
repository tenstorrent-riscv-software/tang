/*
 * SPDX-License-Identifier: Apache-2.0
 * SPDX-FileCopyrightText: 2026 Tenstorrent USA, Inc.
 */

#ifndef __CPL_H__
#define __CPL_H__

/*
 * Write the Atlantis P-state table to the CPL firmware's init table.
 */
void cpl_init_pstate(void);

/*
 * Write the PLL parameters for each Atlantis P-state to the CPL firmware's
 * init table.
 */
void cpl_init_pll(void);

/*
 * Write the fw_table_fuse_config table to the CPL firmware.
 */
void cpl_init_fuse(void);

#endif /* __CPL_H__ */
