#ifndef FILTERS_H
#define FILTERS_H

#include "image.h"

/* Classic & learning-friendly color/point filters */
int apply_invert(const Image *src, Image *dst);
int apply_grayscale(const Image *src, Image *dst);
int apply_sepia(const Image *src, Image *dst);
int apply_posterize(const Image *src, Image *dst);
int apply_vignette(const Image *src, Image *dst);

/* Color mapping / stylized palettes */
int apply_thermal(const Image *src, Image *dst);
int apply_vaporwave(const Image *src, Image *dst);
int apply_false_color(const Image *src, Image *dst);

/* Convolution & spatial filters */
int apply_blur(const Image *src, Image *dst);
int apply_sharpen(const Image *src, Image *dst);
int apply_edge_detect(const Image *src, Image *dst);
int apply_emboss(const Image *src, Image *dst);
int apply_pixelate(const Image *src, Image *dst);

/* Geometric distortion filters */
int apply_fisheye(const Image *src, Image *dst);
int apply_kaleidoscope(const Image *src, Image *dst);
int apply_heat_haze(const Image *src, Image *dst);

/* Retro, glitch & post-processing effects */
int apply_crt(const Image *src, Image *dst);
int apply_vhs(const Image *src, Image *dst);
int apply_neon(const Image *src, Image *dst);
int apply_bloom(const Image *src, Image *dst);
int apply_glitch(const Image *src, Image *dst);

/* Artistic & painterly effects */
int apply_oil_paint(const Image *src, Image *dst);
int apply_watercolor(const Image *src, Image *dst);
int apply_impressionism(const Image *src, Image *dst);
int apply_pastel(const Image *src, Image *dst);

/* Printmaking & darkroom effects */
int apply_halftone(const Image *src, Image *dst);
int apply_duotone(const Image *src, Image *dst);
int apply_solarize(const Image *src, Image *dst);
int apply_sketch(const Image *src, Image *dst);

/* Stylized distortion & symmetry effects */
int apply_chromatic(const Image *src, Image *dst);
int apply_swirl(const Image *src, Image *dst);
int apply_wave(const Image *src, Image *dst);
int apply_mirror(const Image *src, Image *dst);

/* Illustration & mosaic effects */
int apply_stained_glass(const Image *src, Image *dst);
int apply_mosaic(const Image *src, Image *dst);
int apply_crosshatch(const Image *src, Image *dst);
int apply_pointillism(const Image *src, Image *dst);

#endif
