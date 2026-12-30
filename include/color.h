#ifndef COLOR_H
#define COLOR_H

#include <stdint.h>

typedef struct {
    uint8_t r, g, b, a;
} Color;

/**
 * Compute perceived brightness (Rec. 709 luminance) in [0.0, 1.0].
 * Human eyes are most sensitive to green, then red, then blue.
 */
static inline float rgb_luminance(uint8_t r, uint8_t g, uint8_t b)
{
    return (0.2126f * r + 0.7152f * g + 0.0722f * b) / 255.0f;
}

/**
 * Linearly interpolate between two colors by t in [0.0, 1.0].
 */
static inline Color color_lerp(Color a, Color b, float t)
{
    Color out;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    out.r = (uint8_t)(a.r + (b.r - a.r) * t + 0.5f);
    out.g = (uint8_t)(a.g + (b.g - a.g) * t + 0.5f);
    out.b = (uint8_t)(a.b + (b.b - a.b) * t + 0.5f);
    out.a = (uint8_t)(a.a + (b.a - a.a) * t + 0.5f);
    return out;
}

#endif
