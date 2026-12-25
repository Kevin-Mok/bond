/* bondnative's C: JPEG, HEIF, halving and BC7. `bootstrap-contract` only declares these;
 * the join step fills them in. Each returns 0 on success and non-zero on failure. Out buffers
 * belong to the caller. */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdatomic.h>
#include <string.h>

#include "bc7enc16.h"

/* This machine has the libturbojpeg and libheif runtime libraries but not their -dev
 * headers, and scripts/cc links the versioned .so files directly. These declarations are
 * the slices of turbojpeg.h 2.1.x and heif.h 1.17.x that this file calls; take them from
 * the real headers if the dev packages are ever installed. */
typedef void *tjhandle;
struct heif_context;
struct heif_image_handle;
struct heif_image;
struct heif_reading_options;
struct heif_decoding_options;
typedef uint32_t heif_item_id;
struct heif_error {
    int code;
    int subcode;
    const char *message;
};

/* The values from those headers. Names are prefixed because the headers are not included. */
#define BOND_TJPF_RGBA 7
#define BOND_TJFLAG_FASTDCT 2048
#define BOND_HEIF_OK 0
#define BOND_HEIF_COLORSPACE_RGB 1
#define BOND_HEIF_CHROMA_INTERLEAVED_RGBA 11
#define BOND_HEIF_CHANNEL_INTERLEAVED 10
/* A caller cannot ask for more decoders than this usefully; the clamp also keeps the cast
 * to libheif's `int` argument inside range. */
#define BOND_HEIF_MAX_THREADS 64u

tjhandle tjInitDecompress(void);
int tjDestroy(tjhandle handle);
int tjDecompressHeader3(tjhandle handle, const unsigned char *jpeg_buf,
                        unsigned long jpeg_size, int *width, int *height,
                        int *jpeg_subsamp, int *jpeg_colorspace);
int tjDecompress2(tjhandle handle, const unsigned char *jpeg_buf,
                  unsigned long jpeg_size, unsigned char *dst_buf, int width,
                  int pitch, int height, int pixel_format, int flags);

struct heif_context *heif_context_alloc(void);
void heif_context_free(struct heif_context *ctx);
void heif_context_set_max_decoding_threads(struct heif_context *ctx, int max_threads);
struct heif_error heif_context_read_from_memory_without_copy(
    struct heif_context *ctx, const void *mem, size_t size,
    const struct heif_reading_options *options);
struct heif_error heif_context_get_primary_image_handle(
    struct heif_context *ctx, struct heif_image_handle **out_handle);
int heif_image_handle_get_number_of_thumbnails(const struct heif_image_handle *handle);
int heif_image_handle_get_list_of_thumbnail_IDs(
    const struct heif_image_handle *handle, heif_item_id *ids, int count);
struct heif_error heif_image_handle_get_thumbnail(
    const struct heif_image_handle *main_handle, heif_item_id thumbnail_id,
    struct heif_image_handle **out_thumbnail_handle);
int heif_image_handle_get_width(const struct heif_image_handle *handle);
int heif_image_handle_get_height(const struct heif_image_handle *handle);
void heif_image_handle_release(const struct heif_image_handle *handle);
struct heif_error heif_decode_image(const struct heif_image_handle *in_handle,
                                    struct heif_image **out_img, int colorspace,
                                    int chroma,
                                    const struct heif_decoding_options *options);
int heif_image_get_width(const struct heif_image *img, int channel);
int heif_image_get_height(const struct heif_image *img, int channel);
const uint8_t *heif_image_get_plane_readonly(const struct heif_image *img,
                                             int channel, int *out_stride);
void heif_image_release(const struct heif_image *img);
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

/* TurboJPEG's scaled size is the ceiling of the dimension divided by the factor, exactly
 * what its own TJSCALED macro computes. */
static uint32_t bond_jpeg_scaled(uint32_t edge, uint32_t eighths) {
    return (edge + eighths - 1u) / eighths;
}

/* The stored thumbnail's handle, or NULL when the image has none or it cannot be opened. */
static struct heif_image_handle *bond_heif_thumbnail(const struct heif_image_handle *main_handle) {
    if (heif_image_handle_get_number_of_thumbnails(main_handle) <= 0) return NULL;
    heif_item_id id = 0;
    if (heif_image_handle_get_list_of_thumbnail_IDs(main_handle, &id, 1) < 1) return NULL;
    struct heif_image_handle *thumb = NULL;
    struct heif_error err = heif_image_handle_get_thumbnail(main_handle, id, &thumb);
    if (err.code != BOND_HEIF_OK || !thumb) return NULL;
    return thumb;
}

/* Releases the chosen handle, the primary handle and the context, in that order. Either
 * handle may be NULL. */
static void bond_heif_close(struct heif_context *ctx,
                            struct heif_image_handle *main_handle,
                            struct heif_image_handle *chosen) {
    if (chosen && chosen != main_handle) heif_image_handle_release(chosen);
    if (main_handle) heif_image_handle_release(main_handle);
    if (ctx) heif_context_free(ctx);
}

int32_t bond_jpeg_info(const uint8_t *src, size_t n, uint32_t *w, uint32_t *h) {
    if (!src || !w || !h || n == 0u) return 2;
    tjhandle jpeg = tjInitDecompress();
    if (!jpeg) return 3;
    int jw = 0, jh = 0, subsamp = 0, colorspace = 0;
    int rc = tjDecompressHeader3(jpeg, src, (unsigned long)n, &jw, &jh, &subsamp, &colorspace);
    tjDestroy(jpeg);
    if (rc != 0 || jw <= 0 || jh <= 0) return 4;
    *w = (uint32_t)jw;
    *h = (uint32_t)jh;
    return 0;
}

int32_t bond_jpeg_rgba(const uint8_t *src, size_t n, uint32_t eighths, uint8_t *out, size_t cap) {
    if (!src || n == 0u) return 2;
    /* 1 is full size; 2, 4 and 8 are the half, quarter and eighth TurboJPEG supports. */
    if (eighths != 1u && eighths != 2u && eighths != 4u && eighths != 8u) return 2;
    tjhandle jpeg = tjInitDecompress();
    if (!jpeg) return 3;
    int jw = 0, jh = 0, subsamp = 0, colorspace = 0;
    int rc = tjDecompressHeader3(jpeg, src, (unsigned long)n, &jw, &jh, &subsamp, &colorspace);
    if (rc != 0 || jw <= 0 || jh <= 0) {
        tjDestroy(jpeg);
        return 4;
    }
    uint32_t sw = bond_jpeg_scaled((uint32_t)jw, eighths);
    uint32_t sh = bond_jpeg_scaled((uint32_t)jh, eighths);
    if (!out || (uint64_t)sw * (uint64_t)sh * 4u > (uint64_t)cap) {
        tjDestroy(jpeg);
        return 3;
    }
    /* Passing the scaled width and height asks TurboJPEG to pick the largest factor that
     * fits, which is exactly 1/eighths for a size made by bond_jpeg_scaled. */
    rc = tjDecompress2(jpeg, src, (unsigned long)n, out, (int)sw, (int)(sw * 4u), (int)sh,
                       BOND_TJPF_RGBA, BOND_TJFLAG_FASTDCT);
    tjDestroy(jpeg);
    return rc == 0 ? 0 : 5;
}

int32_t bond_heif_info(const uint8_t *src, size_t n, uint32_t stored_thumb, uint32_t *w, uint32_t *h) {
    if (!src || !w || !h || n == 0u) return 2;
    struct heif_context *ctx = heif_context_alloc();
    if (!ctx) return 3;
    struct heif_error err = heif_context_read_from_memory_without_copy(ctx, src, n, NULL);
    if (err.code != BOND_HEIF_OK) {
        heif_context_free(ctx);
        return 4;
    }
    struct heif_image_handle *main_handle = NULL;
    err = heif_context_get_primary_image_handle(ctx, &main_handle);
    if (err.code != BOND_HEIF_OK || !main_handle) {
        if (main_handle) heif_image_handle_release(main_handle);
        heif_context_free(ctx);
        return 4;
    }
    struct heif_image_handle *chosen = main_handle;
    if (stored_thumb == 1u) {
        struct heif_image_handle *thumb = bond_heif_thumbnail(main_handle);
        if (thumb) chosen = thumb;
    }
    int iw = heif_image_handle_get_width(chosen);
    int ih = heif_image_handle_get_height(chosen);
    bond_heif_close(ctx, main_handle, chosen);
    if (iw <= 0 || ih <= 0) return 5;
    *w = (uint32_t)iw;
    *h = (uint32_t)ih;
    return 0;
}

int32_t bond_heif_rgba(const uint8_t *src, size_t n, uint32_t stored_thumb, uint32_t threads, uint8_t *out, size_t cap) {
    if (!src || n == 0u || !out) return 2;
    struct heif_context *ctx = heif_context_alloc();
    if (!ctx) return 3;
    /* `threads` reaches the decoder through libheif's own cap; 0 leaves its default. */
    if (threads > 0u) {
        heif_context_set_max_decoding_threads(ctx, threads > BOND_HEIF_MAX_THREADS ? BOND_HEIF_MAX_THREADS : (int)threads);
    }
    struct heif_error err = heif_context_read_from_memory_without_copy(ctx, src, n, NULL);
    if (err.code != BOND_HEIF_OK) {
        heif_context_free(ctx);
        return 4;
    }
    struct heif_image_handle *main_handle = NULL;
    err = heif_context_get_primary_image_handle(ctx, &main_handle);
    if (err.code != BOND_HEIF_OK || !main_handle) {
        if (main_handle) heif_image_handle_release(main_handle);
        heif_context_free(ctx);
        return 4;
    }
    struct heif_image_handle *chosen = main_handle;
    if (stored_thumb == 1u) {
        struct heif_image_handle *thumb = bond_heif_thumbnail(main_handle);
        if (thumb) chosen = thumb;
    }
    int w = heif_image_handle_get_width(chosen);
    int h = heif_image_handle_get_height(chosen);
    if (w <= 0 || h <= 0) {
        bond_heif_close(ctx, main_handle, chosen);
        return 4;
    }
    if ((uint64_t)w * (uint64_t)h * 4u > (uint64_t)cap) {
        bond_heif_close(ctx, main_handle, chosen);
        return 3;
    }
    /* libheif calls the RGB colorspace `heif_colorspace_RGB`; the RGBA part is the chroma. */
    struct heif_image *img = NULL;
    err = heif_decode_image(chosen, &img, BOND_HEIF_COLORSPACE_RGB,
                            BOND_HEIF_CHROMA_INTERLEAVED_RGBA, NULL);
    if (err.code != BOND_HEIF_OK || !img) {
        if (img) heif_image_release(img);
        bond_heif_close(ctx, main_handle, chosen);
        return 5;
    }
    int stride = 0;
    const uint8_t *plane = heif_image_get_plane_readonly(img, BOND_HEIF_CHANNEL_INTERLEAVED,
                                                         &stride);
    int iw = heif_image_get_width(img, BOND_HEIF_CHANNEL_INTERLEAVED);
    int ih = heif_image_get_height(img, BOND_HEIF_CHANNEL_INTERLEAVED);
    if (!plane || iw < w || ih < h || stride < w * 4) {
        heif_image_release(img);
        bond_heif_close(ctx, main_handle, chosen);
        return 6;
    }
    for (int y = 0; y < h; y++) {
        memcpy(&out[(size_t)y * (size_t)w * 4u], &plane[(size_t)y * (size_t)stride],
               (size_t)w * 4u);
    }
    heif_image_release(img);
    bond_heif_close(ctx, main_handle, chosen);
    return 0;
}

int32_t bond_halve(const uint8_t *rgba, size_t n, uint32_t w, uint32_t h, uint8_t *out, size_t cap) {
    if (!rgba || !out || w == 0u || h == 0u) return 2;
    if ((uint64_t)w * (uint64_t)h * 4u > (uint64_t)n) return 3;
    uint32_t dw = w / 2u, dh = h / 2u;
    if (dw == 0u) dw = 1u;
    if (dh == 0u) dh = 1u;
    if ((uint64_t)dw * (uint64_t)dh * 4u > (uint64_t)cap) return 3;
    for (uint32_t dy = 0; dy < dh; dy++) {
        uint32_t y0 = dy * 2u, y1 = y0 + 2u;
        if (y1 > h) y1 = h;
        for (uint32_t dx = 0; dx < dw; dx++) {
            uint32_t x0 = dx * 2u, x1 = x0 + 2u;
            if (x1 > w) x1 = w;
            uint64_t sum[4] = {0, 0, 0, 0};
            uint32_t count = (x1 - x0) * (y1 - y0);
            for (uint32_t sy = y0; sy < y1; sy++) {
                for (uint32_t sx = x0; sx < x1; sx++) {
                    for (uint32_t c = 0u; c < 4u; c++) {
                        sum[c] += rgba[((size_t)sy * (size_t)w + (size_t)sx) * 4u + c];
                    }
                }
            }
            uint8_t *dst = &out[((size_t)dy * (size_t)dw + (size_t)dx) * 4u];
            for (uint32_t c = 0u; c < 4u; c++) dst[c] = (uint8_t)(sum[c] / count);
        }
    }
    return 0;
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

/* X11 window control for the video player's child window. bvid's `Screen` makes, maps,
 * resizes, unmaps and closes that window (and it must be left to, since Xlib ends the process
 * when a request names a stale window); this file only opens the display first, reads a
 * window's client size and finds mpv's own child window inside the one bvid made.
 * `BOND_X11` is set by the package's Linux link, so a build of this file without it (the bc7
 * fixture generator) needs no X11 symbols. One connection, opened and used only on the UI
 * thread; XInitThreads goes first because the player's connection runs on other threads. */
#if defined(BOND_X11)
#include <X11/Xlib.h>

static Display *bond_x11_display;

static Display *bond_x11_open(void) {
    if (bond_x11_display) return bond_x11_display;
    if (!XInitThreads()) return NULL;
    bond_x11_display = XOpenDisplay(NULL);
    return bond_x11_display;
}

int32_t bond_x11_init(void) { return bond_x11_open() ? 0 : 2; }

/* A window's client size in pixels. The X server holds it, so a resize reaches us without a
 * frame-size readback. `out` stays 0 when the window is gone. */
int32_t bond_x11_size(uint64_t win, uint32_t *w, uint32_t *h) {
    if (!w || !h) return 2;
    *w = 0u;
    *h = 0u;
    Display *d = bond_x11_open();
    if (!d || win == 0u) return 2;
    XWindowAttributes a;
    if (!XGetWindowAttributes(d, (Window)win, &a)) return 3;
    *w = (uint32_t)a.width;
    *h = (uint32_t)a.height;
    return 0;
}

/* The first child of `parent`, where mpv puts its own window; `out` stays 0 when there is none. */
int32_t bond_x11_child(uint64_t parent, uint64_t *out) {    if (!out) return 2;
    *out = 0u;
    Display *d = bond_x11_open();
    if (!d || parent == 0u) return 2;
    Window root = 0, parent_of = 0, *children = NULL;
    unsigned int n = 0;
    if (!XQueryTree(d, (Window)parent, &root, &parent_of, &children, &n)) return 3;
    if (children) {
        if (n > 0u) *out = (uint64_t)children[0];
        XFree(children);
    }
    return n > 0u ? 0 : 1;
}
#endif

