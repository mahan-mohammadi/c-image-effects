/**
 * Grayscale Filter
 *
 * Converts RGB to perceived brightness using Rec. 709 luminance weights:
 *   Y = 0.2126 * R + 0.7152 * G + 0.0722 * B
 */
#include "filters.h"
#include "color.h"

int apply_grayscale(const Image *src, Image *dst)
{
    if (!image_alloc_like(src, dst))
        return 0;

    size_t total = (size_t)src->width * (size_t)src->height * (size_t)src->channels;
    for (size_t i = 0; i < total; i += (size_t)src->channels) {
        uint8_t gray = to_u8(rgb_luminance(src->data[i], src->data[i + 1], src->data[i + 2]) * 255.0f);
        dst->data[i + 0] = gray;
        dst->data[i + 1] = gray;
        dst->data[i + 2] = gray;
        if (src->channels >= 4)
            dst->data[i + 3] = src->data[i + 3];
    }

    return 1;
}
