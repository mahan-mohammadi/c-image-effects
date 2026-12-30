#include "filters.h"
#include "color.h"

#include <math.h>
#include <stdlib.h>

/**
 * Impasto Effect: Thick, raised oil-paint ridges with directional lighting.
 *
 * Concept:
 *   Impasto builds a physical height field from the image's luminance and
 *   local gradient, then shades the surface with a directional light (bump
 *   mapping / Lambertian + specular). High-contrast brush ridges catch warm
 *   highlights on their sunlit side and cast subtle shadows on the opposite
 *   side, while colors are slightly smoothed along a painterly radius.
 */
int apply_impasto(const Image *src, Image *dst)
{
    if (!src || !dst || !src->data) return 0;
    if (!image_alloc_like(src, dst)) return 0;

    const int w = src->width;
    const int h = src->height;

    /* Normalized directional light vector (upper-left key light). */
    const float lx = -0.55f;
    const float ly = -0.55f;
    const float lz =  0.63f;

    /* Precompute a luminance height map with a gentle stroke modulation. */
    float *height = (float *)malloc((size_t)w * (size_t)h * sizeof(float));
    if (!height) return 0;

    int y;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            uint8_t px[4];
            image_get_pixel(src, x, y, px);
            float lum = rgb_luminance(px[0], px[1], px[2]);
            /* Add subtle diagonal brush-ridge texture using sin waves. */
            float ridge = 0.08f * sinf((float)x * 0.45f + (float)y * 0.25f)
                        + 0.04f * cosf((float)x * 0.18f - (float)y * 0.52f);
            height[(size_t)y * (size_t)w + (size_t)x] = lum + ridge;
        }
    }

#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            /* Compute central-difference surface gradients (dh/dx, dh/dy). */
            int xl = clamp_int(x - 1, 0, w - 1);
            int xr = clamp_int(x + 1, 0, w - 1);
            int yu = clamp_int(y - 1, 0, h - 1);
            int yd = clamp_int(y + 1, 0, h - 1);

            float dx = height[(size_t)y * (size_t)w + (size_t)xr]
                     - height[(size_t)y * (size_t)w + (size_t)xl];
            float dy = height[(size_t)yd * (size_t)w + (size_t)x]
                     - height[(size_t)yu * (size_t)w + (size_t)x];

            /* Amplify slope to accentuate thick paint ridges. */
            const float relief = 3.2f;
            float nx = -dx * relief;
            float ny = -dy * relief;
            float nz = 1.0f;
            float inv_len = 1.0f / sqrtf(nx * nx + ny * ny + nz * nz);
            nx *= inv_len;
            ny *= inv_len;
            nz *= inv_len;

            /* Lambertian diffuse + soft specular highlight. */
            float diff = nx * lx + ny * ly + nz * lz;
            if (diff < 0.0f) diff = 0.0f;

            /* Halfway vector approximation for a glossy oil sheen. */
            float spec = powf(diff, 14.0f) * 0.45f;
            float shade = 0.68f + 0.52f * diff;

            /* Small 3x3 weighted average for thick blended brush pigment. */
            float sr = 0.0f, sg = 0.0f, sb = 0.0f;
            for (int ky = -1; ky <= 1; ky++) {
                for (int kx = -1; kx <= 1; kx++) {
                    uint8_t sp[4];
                    image_get_pixel(src, x + kx, y + ky, sp);
                    float weight = (kx == 0 && ky == 0) ? 4.0f : 1.0f;
                    sr += (float)sp[0] * weight;
                    sg += (float)sp[1] * weight;
                    sb += (float)sp[2] * weight;
                }
            }
            sr /= 12.0f;
            sg /= 12.0f;
            sb /= 12.0f;

            uint8_t center[4];
            image_get_pixel(src, x, y, center);

            uint8_t out[4];
            out[0] = to_u8(sr * shade + spec * 255.0f);
            out[1] = to_u8(sg * shade + spec * 245.0f);
            out[2] = to_u8(sb * shade + spec * 230.0f);
            out[3] = center[3];
            image_set_pixel(dst, x, y, out);
        }
    }

    free(height);
    return 1;
}
