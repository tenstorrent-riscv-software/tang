#pragma once

#include <stdint.h>

typedef struct {
    uint64_t scharveststrap : 8;
    uint64_t rsvd98 : 2;
    uint64_t exportrestrictionenabled : 1;
    uint64_t iocoherencydisable : 1;
    uint64_t rsvd1512 : 4;
    uint64_t core0enable : 1;
    uint64_t core0vid : 3;
    uint64_t core1enable : 1;
    uint64_t core1vid : 3;
    uint64_t core2enable : 1;
    uint64_t core2vid : 3;
    uint64_t core3enable : 1;
    uint64_t core3vid : 3;
    uint64_t core4enable : 1;
    uint64_t core4vid : 3;
    uint64_t core5enable : 1;
    uint64_t core5vid : 3;
    uint64_t core6enable : 1;
    uint64_t core6vid : 3;
    uint64_t core7enable : 1;
    uint64_t core7vid : 3;
    uint64_t debugenable : 2;
    uint64_t claenable : 1;
    uint64_t traceenable : 1;
    uint64_t dstenable : 1;
    uint64_t jtag2uarchenable : 1;
    uint64_t rsvd6254 : 9;
    uint64_t lock : 1;
} CrClusterFuseCsr_s;
