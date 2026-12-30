#ifndef IMAGE_H
#define IMAGE_H

#include <stdint.h>
#include <stddef.h>

/**
 * Represents a 2D RGBA image stored in row-major order.
 * Each pixel occupies `channels` bytes (always 4: R, G, B, A).
 */
typedef struct {
    int width;
    int height;
    int channels;
    uint8_t *data;
} Image;

/* Lifecycle */
Image *image_load(const char *filename);
Image *image_create(int width, int height, int channels);
int    image_alloc_like(const Image *src, Image *dst);
int    image_save(const Image *img, const char *filename);
void   image_free(Image *img);

/* Safe pixel helpers */
static inline int clamp_int(int v, int lo, int hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static inline float clamp_float(float v, float lo, float hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static inline uint8_t to_u8(float v)
{
    if (v < 0.0f) return 0;
    if (v > 255.0f) return 255;
    return (uint8_t)(v + 0.5f);
}

static inline size_t pixel_index(const Image *img, int x, int y)
{
    return ((size_t)y * (size_t)img->width + (size_t)x) * (size_t)img->channels;
}

void image_get_pixel(const Image *img, int x, int y, uint8_t out[4]);
void image_set_pixel(Image *img, int x, int y, const uint8_t px[4]);
void image_sample_bilinear(const Image *img, float x, float y, uint8_t out[4]);

#endif
