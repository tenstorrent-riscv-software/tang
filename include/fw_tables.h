/*
 * Copyright 2025 Tenstorrent AI ULC
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef ZEPHYR_INCLUDE_SUBSYS_FW_TABLES_H_
#define ZEPHYR_INCLUDE_SUBSYS_FW_TABLES_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <tenstorrent/cpl_csr/cr_csr.h>

#define MAX_PSTATES 8
#define PMNW_REG_PORTAL 4

/*
 * @brief Common PSTATE offset identifiers in table
 */
enum PSTATE_ID {
	PSTATE_TJSHUTDOWN = 0, /* Offset in pstate_table for TJSHUTDOWN state, FW implementation disallows OS (CPU) from requesting TJSHUTDOWN */
	PSTATE_P0 = 1, /* P0 (boot) PSTATE offset in pstate_table */
	PSTATE_P1,
	PSTATE_P2,
	PSTATE_P3,
};

/**
 * @brief Power target definition
 * Based on SSDT _PSS package structure
 * Currently only the frequency in this table is used (for the PLL)
 */
struct pstate {
	uint32_t frequency_mhz;
	uint32_t power_mw;
	uint32_t transition_latency_us; /* Microseconds */
	uint32_t bus_master_latency_us; /* Microseconds */
	uint64_t control;
	uint64_t status;
};

/**
 * @brief Pll parameters for each p-State
 */
struct pstate_pll_parameters_value {
    uint32_t pll_parameters_0;
    uint32_t pll_parameters_1;
    uint32_t pll_parameters_2;
    uint32_t pll_parameters_3;
};
struct pstate_pll_parameters_valid {
    uint8_t  pll_parameters_0_valid; 
    uint8_t  pll_parameters_1_valid; 
    uint8_t  pll_parameters_2_valid; 
    uint8_t  pll_parameters_3_valid; 
};

struct  pstate_pll_parameters {
  struct pstate_pll_parameters_valid valid ;
  struct pstate_pll_parameters_value value;
};

/*
 * @brief Communication structure between in SMC and CPL.
 * SMC sets LSB (smc_cpl_req_valid) to 1 afyer placing a request.
 * CPL performs the request and sets the req_valid to 0.
 */
struct s_smc_cpl_comm_req {
    uint64_t smc_cpl_req_valid : 1;
    uint64_t smc_cpl_req_read_req : 1;
    uint64_t smc_cpl_req_rsvd : 18;
    uint64_t smc_cpl_req_addr: 8;
    uint64_t smc_cpl_req_thub_id: 4;
    uint64_t smc_cpl_req_data : 32;
};

/**
 * @brief Firmware table init data
 */
struct fw_table_init {
	uint32_t marker0;
	uint32_t pstate_count;
	uint32_t marker1;
	struct pstate pstate_table[MAX_PSTATES];
	uint32_t marker2;
        struct pstate_pll_parameters pll_params[MAX_PSTATES];
	uint32_t marker3;
	uint8_t max_cstate_limit;     //Highest C-state Supported
	uint32_t marker4;
	uint8_t current_cstate_limit; //Current C-state allowed, dynamically updated by external agent
	uint32_t marker5;
	uint32_t highest_frequency_mhz;
	uint32_t marker6;
	struct s_smc_cpl_comm_req smc_cpl_comm_req[PMNW_REG_PORTAL] ;
};

/**
 * @brief Cluster Fuse Configuration
 * Bit-field layout is the generated CrClusterFuseCsr_s from cr_csr.h; the
 * union adds raw 64-bit access.
 */
typedef union {
	CrClusterFuseCsr_s reg;
	uint64_t val;
} CrClusterFuseCsr;

/**
 * @brief Fuse Table data
 */
struct fw_table_fuse_config {
	CrClusterFuseCsr cluster_fuse; /* Offset 0x0 */
	uint64_t core_reset_addr; /* Offset 0x8 */
	char fw_sha[26]; /* Offset 0x10 */
	char sdk_version[18]; /* Offset 0x2a */
};

/**
 * @brief Get firmware table init address
 */
const struct fw_table_init *get_init(void);

/**
 * @brief Get firmware table fuse config address
 */
const struct fw_table_fuse_config *get_fuse_config(void);

#ifdef __cplusplus
}
#endif

#endif /* ZEPHYR_INCLUDE_SUBSYS_FW_TABLES_H_ */
