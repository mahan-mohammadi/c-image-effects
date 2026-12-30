#include "image.h"
#include "color.h"

#include <stdint.h>

/*
 * ASCII Art Effect
 * ----------------
 * Concept: Quantizes the image into 6x8 character cells. Each cell's average
 * luminance selects one of 8 procedural 5x7 bitmap glyphs ordered from empty
 * (dark) to dense (bright), drawn in a crisp phosphor-green tint over a dark
 * terminal background.
 */

static const uint8_t GLYPHS[8][7] = {
    /* 0: space */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },
    /* 1: '.' */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C },
    /* 2: ':' */
    { 0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00 },
    /* 3: '-' */
    { 0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00 },
    /* 4: '+' */
    { 0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00 },
    /* 5: '*' */
    { 0x00, 0x15, 0x0E, 0x1F, 0x0E, 0x15, 0x00 },
    /* 6: '#' */
    { 0x0A, 0x0A, 0x1F, 0x0A, 0x1F, 0x0A, 0x0A },
    /* 7: '@' */
    { 0x0E, 0x11, 0x17, 0x15, 0x17, 0x10, 0x0E }
};

int apply_ascii_art(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    const int w = src->width;
    const int h = src->height;
    const int cell_w = 6;
    const int cell_h = 8;

    for (int cy = 0; cy < h; cy += cell_h) {
        for (int cx = 0; cx < w; cx += cell_w) {
            float lum_sum = 0.0f;
            float r_sum = 0.0f, g_sum = 0.0f, b_sum = 0.0f;
            int count = 0;

            int y_end = (cy + cell_h < h) ? (cy + cell_h) : h;
            int x_end = (cx + cell_w < w) ? (cx + cell_w) : w;

            for (int y = cy; y < y_end; ++y) {
                for (int x = cx; x < x_end; ++x) {
                    uint8_t px[4];
                    image_get_pixel(src, x, y, px);
                    lum_sum += rgb_luminance(px[0], px[1], px[2]);
                    r_sum += (float)px[0];
                    g_sum += (float)px[1];
                    b_sum += (float)px[2];
                    ++count;
                }
            }

            float avg_lum = (count > 0) ? (lum_sum / (float)count) : 0.0f;
            int g_idx = clamp_int((int)(avg_lum * 8.0f), 0, 7);

            /* Blend original color slightly with classic terminal green */
            float inv_c = (count > 0) ? (1.0f / (float)count) : 0.0f;
            uint8_t fg_r = to_u8(r_sum * inv_c * 0.45f + 20.0f);
            uint8_t fg_g = to_u8(g_sum * inv_c * 0.45f + 140.0f);
            uint8_t fg_b = to_u8(b_sum * inv_c * 0.45f + 45.0f);

            for (int y = cy; y < y_end; ++y) {
                int gy = y - cy;
                for (int x = cx; x < x_end; ++x) {
                    int gx = x - cx;
                    int bit = 0;
                    if (gy < 7 && gx < 5) {
                        bit = (GLYPHS[g_idx][gy] >> (4 - gx)) & 1;
                    }

                    uint8_t out[4];
                    if (bit) {
                        out[0] = fg_r;
                        out[1] = fg_g;
                        out[2] = fg_b;
                    } else {
                        out[0] = 10;
                        out[1] = 14;
                        out[2] = 12;
                    }
                    out[3] = 255;
                    image_set_pixel(dst, x, y, out);
                }
            }
        }
    }

    return 0;
}
