#include "image.h"
#include "color.h"

#include <math.h>

/**
 * Thin-film interference (soap bubble / oil slick) effect.
 *
 * When light hits a thin transparent film, waves reflected from the top and
 * bottom surfaces interfere constructively or destructively depending on the
 * optical path difference delta = 2 * n * d * cos(theta) and wavelength lambda:
 *   I(lambda) = 0.5 + 0.5 * cos(2 * pi * delta / lambda)
 *
 * We approximate film thickness d(x, y) using local image luminance plus a
 * smooth spatial wave, then evaluate the interference cosine at approximate
 * RGB wavelengths (650 nm, 532 nm, 460 nm) and screen-blend it onto the image.
 */
int apply_thin_film(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    int w = src->width;
    int h = src->height;
    int ch = src->channels;
    const float two_pi = 6.28318530718f;

    /* Representative wavelengths in nanometers */
    const float lam_r = 650.0f;
    const float lam_g = 532.0f;
    const float lam_b = 460.0f;

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < h; y++) {
        float ny = (float)y / (float)(h > 1 ? h - 1 : 1);
        for (int x = 0; x < w; x++) {
            float nx = (float)x / (float)(w > 1 ? w - 1 : 1);
            size_t idx = ((size_t)y * (size_t)w + (size_t)x) * (size_t)ch;

            float lum = rgb_luminance(src->data[idx + 0], src->data[idx + 1], src->data[idx + 2]);

            /* Smooth thickness variation modulated by scene luminance (in nm) */
            float wave = sinf(nx * 5.2f + ny * 3.1f) * 140.0f + cosf(nx * 2.7f - ny * 4.8f) * 110.0f;
            float opd = 420.0f + lum * 520.0f + wave;

            float ir = 0.5f + 0.5f * cosf(two_pi * opd / lam_r);
            float ig = 0.5f + 0.5f * cosf(two_pi * opd / lam_g);
            float ib = 0.5f + 0.5f * cosf(two_pi * opd / lam_b);

            float sr = (float)src->data[idx + 0] / 255.0f;
            float sg = (float)src->data[idx + 1] / 255.0f;
            float sb = (float)src->data[idx + 2] / 255.0f;

            /* Blend iridescence strongly in midtones, gently in pure black/white */
            float weight = 0.42f;
            float r = sr * (1.0f - weight) + (sr * 0.45f + ir * 0.85f) * weight;
            float g = sg * (1.0f - weight) + (sg * 0.45f + ig * 0.85f) * weight;
            float b = sb * (1.0f - weight) + (sb * 0.45f + ib * 0.85f) * weight;

            dst->data[idx + 0] = to_u8(r * 255.0f);
            dst->data[idx + 1] = to_u8(g * 255.0f);
            dst->data[idx + 2] = to_u8(b * 255.0f);
            dst->data[idx + 3] = src->data[idx + 3];
        }
    }

    return 1;
}
