/**
 * False Color Filter
 *
 * Maps luminance smoothly across the visible spectrum (blue -> cyan ->
 * green -> yellow -> red), commonly used in scientific visualization.
 */
#include "filters.h"
#include "color.h"

int apply_false_color(const Image *src, Image *dst)
{
    if (!image_alloc_like(src, dst))
        return 0;

    static const Color stops[5] = {
        {   0,   0, 180, 255 },  /* blue */
        {   0, 200, 220, 255 },  /* cyan */
        {  30, 220,  60, 255 },  /* green */
        { 250, 230,  20, 255 },  /* yellow */
        { 230,  30,  20, 255 }   /* red */
    };

    size_t total = (size_t)src->width * (size_t)src->height * (size_t)src->channels;
    for (size_t i = 0; i < total; i += (size_t)src->channels) {
        float lum = rgb_luminance(src->data[i], src->data[i + 1], src->data[i + 2]);
        float scaled = lum * 4.0f;
        int idx = clamp_int((int)scaled, 0, 3);
        float t = scaled - (float)idx;

        Color c = color_lerp(stops[idx], stops[idx + 1], t);
        dst->data[i + 0] = c.r;
        dst->data[i + 1] = c.g;
        dst->data[i + 2] = c.b;
        if (src->channels >= 4)
            dst->data[i + 3] = src->data[i + 3];
    }

    return 1;
}
