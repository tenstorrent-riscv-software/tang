/*
 * SPDX-License-Identifier: Apache-2.0
 * SPDX-FileCopyrightText: 2026 Tenstorrent USA, Inc.
 */

#ifndef __ASC_INTERRUPTS_H__
#define __ASC_INTERRUPTS_H__

/*
 * Connect and enable the handlers of the interrupts the Ascalon subsystem
 * raises to the RCPU.
 */
void asc_interrupts_init(void);

#endif /* __ASC_INTERRUPTS_H__ */
