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

/*
 * Disable all NMI on the Ascalon cores.
 */
void cpl_disable_nmi(void);

/*
 * Request a pstate change to the CPL and wait for completion.
 *
 * @param pstate index in the pstate table
 * Returns 0, -EINVAL if there is no such pstate, -ETIMEDOUT if the CPL firmware
 * did not answer, or -EIO if it aborted the change.
 */
int cpl_set_pstate(unsigned int pstate);

/*
 * Start the CPL, raise the cluster to the 1380 MHz pstate, then have the CPL
 * start the Ascalon cores
 *
 * Returns 0, or -ETIMEDOUT if the CPL firmware did not report config done.
 */
int cpl_start(void);

#endif /* __CPL_H__ */
