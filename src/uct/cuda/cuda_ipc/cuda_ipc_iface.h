/**
 * Copyright (c) NVIDIA CORPORATION & AFFILIATES, 2018-2026. ALL RIGHTS RESERVED.
 * See file LICENSE for terms.
 */

#ifndef UCT_CUDA_IPC_IFACE_H
#define UCT_CUDA_IPC_IFACE_H

#include <uct/base/uct_iface.h>
#include <uct/cuda/base/cuda_iface.h>
#include <ucs/arch/cpu.h>
#include <ucs/time/time.h>
#include <cuda.h>
#include <stdio.h>
#include <stdlib.h>

#include "cuda_ipc_md.h"
#include "cuda_ipc_cache.h"


#define UCT_CUDA_IPC_MAX_PEERS 128


typedef enum {
    UCT_CUDA_IPC_DEVICE_ADDR_FLAG_MNNVL  = UCS_BIT(0),
    UCT_CUDA_IPC_DEVICE_ADDR_FLAG_FABRIC = UCS_BIT(1)
} uct_cuda_ipc_device_addr_flags_t;


typedef struct {
    uint64_t system_uuid;
    uint8_t  flags; /* uct_cuda_ipc_device_addr_flags_t */
} UCS_S_PACKED uct_cuda_ipc_device_addr_t;


/* Device address extended with the NVLink domain, sent if FLAG_MNNVL is set */
typedef struct {
    uct_cuda_ipc_device_addr_t super;
    uint64_t                   nvlink_domain;
} UCS_S_PACKED uct_cuda_ipc_mnnvl_device_addr_t;


typedef struct {
    unsigned                max_poll;            /* query attempts w.o success */
    unsigned                max_streams;         /* # concurrent streams for || progress*/
    unsigned                max_cuda_ipc_events; /* max mpool entries */
    ucs_on_off_auto_value_t enable_get_zcopy;    /* enable get_zcopy except for specific platforms */
    double                  bandwidth;           /* estimated bandwidth */
    double                  latency;             /* estimated latency */
    double                  overhead;            /* estimated CPU overhead */
    int                     enable_same_process; /* enable cuda_ipc for same pid same device */
} uct_cuda_ipc_iface_config_params_t;


typedef struct {
    uct_cuda_iface_t                   super;
    uct_cuda_ipc_iface_config_params_t config;
} uct_cuda_ipc_iface_t;


typedef struct {
    uct_iface_config_t                 super;
    uct_cuda_ipc_iface_config_params_t params;
} uct_cuda_ipc_iface_config_t;


typedef struct {
    size_t                 count;
    uct_cuda_ipc_mapping_t *entries;
} uct_cuda_ipc_sgl_mapping_t;


/* CUDA_IPC_SGL_TRACE=1 prints the time of the mapping loop, of the batch copy
 * call and of the release loop of every SGL operation on stderr */
static UCS_F_ALWAYS_INLINE int uct_cuda_ipc_sgl_trace_enabled(void)
{
    static int enabled = -1;

    if (ucs_unlikely(enabled < 0)) {
        enabled = (getenv("CUDA_IPC_SGL_TRACE") != NULL);
    }

    return enabled;
}


static UCS_F_ALWAYS_INLINE void
uct_cuda_ipc_sgl_mapping_destroy(uct_cuda_ipc_sgl_mapping_t *mapping,
                                 CUdevice cuda_device, int enable_cache)
{
    const int trace        = uct_cuda_ipc_sgl_trace_enabled();
    const size_t count     = mapping->count;
    const ucs_time_t start = trace ? ucs_get_time() : 0;
    size_t i;

    for (i = 0; i < mapping->count; i++) {
        uct_cuda_ipc_unmap_memhandle(&mapping->entries[i], cuda_device,
                                     enable_cache);
    }

    ucs_free(mapping);

    if (trace) {
        fprintf(stderr, "[ucx-sgl] release count=%zu us=%.1f\n", count,
                ucs_time_to_usec(ucs_get_time() - start));
    }
}


typedef struct {
    uct_cuda_event_desc_t      super;
    uct_cuda_ipc_mapping_t     mapping;
    CUdevice                   cuda_device;
    uct_cuda_ipc_sgl_mapping_t *sgl_mapping;
} uct_cuda_ipc_event_desc_t;


typedef struct {
    uct_cuda_ctx_rsc_t    super;
    uct_cuda_queue_desc_t queue_desc[UCT_CUDA_IPC_MAX_PEERS];
} uct_cuda_ipc_ctx_rsc_t;

#endif
