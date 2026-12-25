/* bondnative's C: JPEG, HEIF, halving and BC7. `bootstrap-contract` only declares these;
 * the join step fills them in. Each returns 0 on success and non-zero on failure, and
 * writes nothing while it is a stub. Out buffers belong to the caller. */

#include <stddef.h>
#include <stdint.h>

/* The stub error: no run here does any work yet. */
#define BOND_STUB ((int32_t)1)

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
    (void)rgba;
    (void)n;
    (void)w;
    (void)h;
    (void)out;
    (void)cap;
    return BOND_STUB;
}
