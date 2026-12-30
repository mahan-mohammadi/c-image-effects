/**
 * Invert Filter
 *
 * Replaces every color channel (R, G, B) with (255 - value)
 * while preserving the alpha channel (A).
 */
#include "filters.h"

int apply_invert(const Image *src, Image *dst)
{
    if (!image_alloc_like(src, dst))
        return 0;

    size_t total = (size_t)src->width * (size_t)src->height * (size_t)src->channels;
    for (size_t i = 0; i < total; i += (size_t)src->channels) {
        dst->data[i + 0] = (uint8_t)(255 - src->data[i + 0]);
        dst->data[i + 1] = (uint8_t)(255 - src->data[i + 1]);
        dst->data[i + 2] = (uint8_t)(255 - src->data[i + 2]);
        if (src->channels >= 4)
            dst->data[i + 3] = src->data[i + 3];
    }

    return 1;
}
