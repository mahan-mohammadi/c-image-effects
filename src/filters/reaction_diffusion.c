#include "filters.h"
#include "color.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>

/*
 * Gray-Scott Reaction-Diffusion Filter
 *
 * Concept:
 *   Alan Turing proposed that organic patterns (spots, stripes, coral,
 *   labyrinths) emerge from two interacting chemicals A and B that diffuse at
 *   different rates and react with each other.
 *
 * PDE (Gray-Scott model):
 *   dA/dt = Da * laplacian(A) - A * B^2 + f * (1 - A)
 *   dB/dt = Db * laplacian(B) + A * B^2 - (k + f) * B
 *
 * Image guidance:
 *   We seed chemical B where the source image is dark or has strong edges,
 *   and modulate the kill rate k slightly by luminance so the reaction grows
 *   organic Turing contours that hug the original image structure.
 */

int apply_reaction_diffusion(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst) return -1;
    if (image_alloc_like(src, dst) != 0) return -1;

    const int w = src->width;
    const int h = src->height;
    const size_t n_pix = (size_t)w * (size_t)h;

    float *A = (float *)malloc(n_pix * sizeof(float));
    float *B = (float *)malloc(n_pix * sizeof(float));
    float *A_next = (float *)malloc(n_pix * sizeof(float));
    float *B_next = (float *)malloc(n_pix * sizeof(float));
    float *lum = (float *)malloc(n_pix * sizeof(float));

    if (!A || !B || !A_next || !B_next || !lum) {
        free(A);
        free(B);
        free(A_next);
        free(B_next);
        free(lum);
        return -1;
    }

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            uint8_t px[4];
            image_get_pixel(src, x, y, px);
            size_t idx = (size_t)y * (size_t)w + (size_t)x;
            float l = rgb_luminance(px[0], px[1], px[2]);
            lum[idx] = l;
            A[idx] = 1.0f;
            /* Seed B on darker structures so patterns nucleate along features. */
            B[idx] = (l < 0.45f) ? (0.45f - l) * 1.8f : 0.0f;
        }
    }

    const float Da = 1.0f;
    const float Db = 0.5f;
    const float f = 0.0545f;
    const float dt = 1.0f;
    const int steps = 45;

    for (int s = 0; s < steps; s++) {
        for (int y = 0; y < h; y++) {
            int ym = (y > 0) ? y - 1 : 0;
            int yp = (y + 1 < h) ? y + 1 : h - 1;
            for (int x = 0; x < w; x++) {
                int xm = (x > 0) ? x - 1 : 0;
                int xp = (x + 1 < w) ? x + 1 : w - 1;

                size_t c = (size_t)y * (size_t)w + (size_t)x;
                size_t l_i = (size_t)y * (size_t)w + (size_t)xm;
                size_t r_i = (size_t)y * (size_t)w + (size_t)xp;
                size_t u_i = (size_t)ym * (size_t)w + (size_t)x;
                size_t d_i = (size_t)yp * (size_t)w + (size_t)x;
                size_t ul = (size_t)ym * (size_t)w + (size_t)xm;
                size_t ur = (size_t)ym * (size_t)w + (size_t)xp;
                size_t dl = (size_t)yp * (size_t)w + (size_t)xm;
                size_t dr = (size_t)yp * (size_t)w + (size_t)xp;

                /* 9-point isotropic Laplacian stencil. */
                float lapA =
                    -A[c] +
                    0.2f * (A[l_i] + A[r_i] + A[u_i] + A[d_i]) +
                    0.05f * (A[ul] + A[ur] + A[dl] + A[dr]);
                float lapB =
                    -B[c] +
                    0.2f * (B[l_i] + B[r_i] + B[u_i] + B[d_i]) +
                    0.05f * (B[ul] + B[ur] + B[dl] + B[dr]);

                float a = A[c];
                float b = B[c];
                float abb = a * b * b;
                /* Slight luminance-driven variation in kill rate k. */
                float k = 0.058f + 0.008f * lum[c];

                A_next[c] = clamp_float(a + (Da * lapA - abb + f * (1.0f - a)) * dt, 0.0f, 1.0f);
                B_next[c] = clamp_float(b + (Db * lapB + abb - (k + f) * b) * dt, 0.0f, 1.0f);
            }
        }
        float *tmp = A; A = A_next; A_next = tmp;
        tmp = B; B = B_next; B_next = tmp;
    }

    /* Blend the organic chemical concentration with the source color palette. */
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            size_t idx = (size_t)y * (size_t)w + (size_t)x;
            uint8_t px[4];
            image_get_pixel(src, x, y, px);

            float t = clamp_float((A[idx] - B[idx]) * 1.15f, 0.0f, 1.0f);
            float ridge = 1.0f - fabsf(2.0f * B[idx] - 0.55f);
            ridge = clamp_float(ridge, 0.0f, 1.0f);

            float r = px[0] * (0.25f + 0.85f * t) + 25.0f * ridge;
            float g = px[1] * (0.25f + 0.85f * t) + 55.0f * ridge;
            float b = px[2] * (0.30f + 0.80f * t) + 70.0f * ridge;

            uint8_t out[4] = {to_u8(r), to_u8(g), to_u8(b), px[3]};
            image_set_pixel(dst, x, y, out);
        }
    }

    free(A);
    free(B);
    free(A_next);
    free(B_next);
    free(lum);
    return 0;
}
