/**
 * Thermal Filter
 *
 * Maps pixel brightness (luminance) to a heat-camera palette:
 *   dark -> deep purple/blue -> magenta -> orange -> yellow -> white
 */
#include "filters.h"
#include "color.h"

int apply_thermal(const Image *src, Image *dst)
{
    if (!image_alloc_like(src, dst))
        return 0;

    static const Color stops[5] = {
        {  10,   0,  40, 255 },  /* cold: dark purple */
        {  40,  10, 160, 255 },  /* cool: royal blue */
        { 180,  20, 140, 255 },  /* warm: magenta */
        { 255, 140,   0, 255 },  /* hot: orange */
        { 255, 255, 200, 255 }   /* hottest: pale yellow-white */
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
