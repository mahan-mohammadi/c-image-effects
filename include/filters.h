#ifndef FILTERS_H
#define FILTERS_H

#include "image.h"

int apply_thermal(const Image *src, Image *dst);
int apply_vaporwave(const Image *src, Image *dst);
int apply_false_color(const Image *src, Image *dst);
int apply_fisheye(const Image *src, Image *dst);
int apply_kaleidoscope(const Image *src, Image *dst);
int apply_crt(const Image *src, Image *dst);
int apply_vhs(const Image *src, Image *dst);
int apply_neon(const Image *src, Image *dst);
int apply_bloom(const Image *src, Image *dst);
int apply_heat_haze(const Image *src, Image *dst);

#endif
