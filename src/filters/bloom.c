/**
 * Bloom Filter
 *
 * Adds a soft glowing halo around bright areas in three steps:
 *   1. Bright-pass: keep only pixels above a luminance threshold.
 *   2. Blur: soften the bright-pass buffer with a separable box blur.
 *   3. Additive blend: add the blurred glow back onto the original image.
 */
#include "filters.h"
#include "color.h"
#include <stdlib.h>

int apply_bloom(const Image *src, Image *dst)
{
    if (!image_alloc_like(src, dst))
        return 0;

    Image *bright = image_create(src->width, src->height, src->channels);
    Image *blurred = image_create(src->width, src->height, src->channels);
    if (!bright || !blurred) {
        image_free(bright);
        image_free(blurred);
        free(dst->data);
        dst->data = NULL;
        return 0;
    }

    const float threshold = 0.58f;
    size_t total = (size_t)src->width * (size_t)src->height * (size_t)src->channels;

    /* Step 1: Extract bright pixels */
    for (size_t i = 0; i < total; i += (size_t)src->channels) {
        float lum = rgb_luminance(src->data[i], src->data[i + 1], src->data[i + 2]);
        float factor = (lum > threshold) ? (lum - threshold) / (1.0f - threshold) : 0.0f;
        bright->data[i + 0] = to_u8((float)src->data[i + 0] * factor);
        bright->data[i + 1] = to_u8((float)src->data[i + 1] * factor);
        bright->data[i + 2] = to_u8((float)src->data[i + 2] * factor);
        if (src->channels >= 4)
            bright->data[i + 3] = 255;
    }

    /* Step 2: Blur bright pixels */
    apply_blur(bright, blurred);
    image_free(bright);

    /* Step 3: Additive blend back onto source */
    for (size_t i = 0; i < total; i += (size_t)src->channels) {
        dst->data[i + 0] = to_u8((float)src->data[i + 0] + (float)blurred->data[i + 0] * 1.1f);
        dst->data[i + 1] = to_u8((float)src->data[i + 1] + (float)blurred->data[i + 1] * 1.1f);
        dst->data[i + 2] = to_u8((float)src->data[i + 2] + (float)blurred->data[i + 2] * 1.1f);
        if (src->channels >= 4)
            dst->data[i + 3] = src->data[i + 3];
    }

    image_free(blurred);
    return 1;
}
