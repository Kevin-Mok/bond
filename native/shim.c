/* bondnative's C: JPEG, HEIF, halving and BC7. `bootstrap-contract` only declares these;
 * the join step fills them in. Each returns 0 on success and non-zero on failure. Out buffers
 * belong to the caller. */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdatomic.h>
#include <string.h>

#include "bc7enc16.h"

/* The stub error: the JPEG, HEIF and halving calls do no work yet. */
#define BOND_STUB ((int32_t)1)
/* Bondly's own limits for bond_bc7: one BC7 page edge and the widest picture it holds. */
#define BOND_BC7_MAX_EDGE 2048u
#define BOND_BC7_BLOCK_BYTES 16u

/* bc7enc16 fills lookup tables that every block reads; fill them once, before the first block.
 * Two threads racing here write the same tables, so the plain flag is enough. */
static bc7enc16_compress_block_params bond_bc7_params;
static atomic_bool bond_bc7_ready;

static void bond_bc7_init(void) {
    if (atomic_load_explicit(&bond_bc7_ready, memory_order_acquire)) return;
    bc7enc16_compress_block_params_init(&bond_bc7_params);
    /* BC7's fastest useful setting: mode 6 alone keeps one partition per block, and linear
     * weights skip the YCbCr pass. Bondly spends the saved time on more pictures per second. */
    bond_bc7_params.m_max_partitions_mode1 = 0;
    bond_bc7_params.m_try_least_squares = BC7ENC16_FALSE;
    bond_bc7_params.m_uber_level = 0;
    bc7enc16_compress_block_params_init_linear_weights(&bond_bc7_params);
    bond_bc7_params.m_perceptual = BC7ENC16_FALSE;
    bc7enc16_compress_block_init();
    atomic_store_explicit(&bond_bc7_ready, true, memory_order_release);
}

int32_t bond_jpeg_info(const uint8_t *src, size_t n, uint32_t *w, uint32_t *h) {
    (void)src;
    (void)n;
    (void)w;
    (void)h;
    return BOND_STUB;
}

int32_t bond_jpeg_rgba(const uint8_t *src, size_t n, uint32_t eighths, uint8_t *out, size_t cap) {
    (void)src;
    (void)n;
    (void)eighths;
    (void)out;
    (void)cap;
    return BOND_STUB;
}

int32_t bond_heif_info(const uint8_t *src, size_t n, uint32_t stored_thumb, uint32_t *w, uint32_t *h) {
    (void)src;
    (void)n;
    (void)stored_thumb;
    (void)w;
    (void)h;
    return BOND_STUB;
}

int32_t bond_heif_rgba(const uint8_t *src, size_t n, uint32_t stored_thumb, uint32_t threads, uint8_t *out, size_t cap) {
    (void)src;
    (void)n;
    (void)stored_thumb;
    (void)threads;
    (void)out;
    (void)cap;
    return BOND_STUB;
}

int32_t bond_halve(const uint8_t *rgba, size_t n, uint32_t w, uint32_t h, uint8_t *out, size_t cap) {
    (void)rgba;
    (void)n;
    (void)w;
    (void)h;
    (void)out;
    (void)cap;
    return BOND_STUB;
}

int32_t bond_bc7(const uint8_t *rgba, size_t n, uint32_t w, uint32_t h, uint8_t *out, size_t cap) {
    if (!rgba || !out || w == 0u || h == 0u || w > BOND_BC7_MAX_EDGE || h > BOND_BC7_MAX_EDGE) return 2;
    if ((uint64_t)w * (uint64_t)h * 4u > (uint64_t)n) return 3;
    uint32_t blocks_w = (w + 3u) / 4u, blocks_h = (h + 3u) / 4u;
    size_t need = (size_t)blocks_w * (size_t)blocks_h * BOND_BC7_BLOCK_BYTES;
    if (cap < need) return 4;
    bond_bc7_init();
    /* A picture whose side is not a multiple of 4 repeats its last row or column into the
     * partial block, so neighbouring pixels never enter the encode. */
    uint8_t block[64];
    for (uint32_t by = 0; by < blocks_h; by++) {
        for (uint32_t bx = 0; bx < blocks_w; bx++) {
            for (uint32_t py = 0; py < 4u; py++) {
                uint32_t y = by * 4u + py;
                if (y >= h) y = h - 1u;
                for (uint32_t px = 0; px < 4u; px++) {
                    uint32_t x = bx * 4u + px;
                    if (x >= w) x = w - 1u;
                    memcpy(&block[(py * 4u + px) * 4u], &rgba[((size_t)y * w + x) * 4u], 4u);
                }
            }
            bc7enc16_compress_block(&out[(size_t)(by * blocks_w + bx) * BOND_BC7_BLOCK_BYTES],
                                    block, &bond_bc7_params);
        }
    }
    return 0;
}
