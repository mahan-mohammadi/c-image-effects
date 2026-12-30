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

/* Analog & film photography effects */
int apply_redscale(const Image *src, Image *dst);
int apply_cross_process(const Image *src, Image *dst);
int apply_halation(const Image *src, Image *dst);
int apply_expired_film(const Image *src, Image *dst);
int apply_double_exposure(const Image *src, Image *dst);
int apply_infrared(const Image *src, Image *dst);
int apply_light_leaks(const Image *src, Image *dst);

/* Printmaking & engraving effects */
int apply_ukiyoe(const Image *src, Image *dst);
int apply_linocut(const Image *src, Image *dst);
int apply_lithography(const Image *src, Image *dst);
int apply_stippling(const Image *src, Image *dst);
int apply_risograph(const Image *src, Image *dst);
int apply_mezzotint(const Image *src, Image *dst);

/* Brushwork & modernist painting effects */
int apply_impasto(const Image *src, Image *dst);
int apply_palette_knife(const Image *src, Image *dst);
int apply_gouache(const Image *src, Image *dst);
int apply_cubism(const Image *src, Image *dst);
int apply_fauvism(const Image *src, Image *dst);
int apply_dry_brush(const Image *src, Image *dst);

/* Glitch, data & signal-art effects */
int apply_datamosh(const Image *src, Image *dst);
int apply_video_feedback(const Image *src, Image *dst);
int apply_chromatic_dispersion(const Image *src, Image *dst);
int apply_pixel_sort(const Image *src, Image *dst);
int apply_ascii_art(const Image *src, Image *dst);
int apply_dithering(const Image *src, Image *dst);
int apply_databend(const Image *src, Image *dst);
int apply_moire(const Image *src, Image *dst);

/* Mathematical & generative art effects */
int apply_voronoi_stippling(const Image *src, Image *dst);
int apply_reaction_diffusion(const Image *src, Image *dst);
int apply_flow_field(const Image *src, Image *dst);
int apply_voronoi_mosaic(const Image *src, Image *dst);
int apply_fractal_flame(const Image *src, Image *dst);
int apply_contour_field(const Image *src, Image *dst);
int apply_quadtree(const Image *src, Image *dst);

/* Optical, lens & physics effects */
int apply_tilt_shift(const Image *src, Image *dst);
int apply_anamorphic(const Image *src, Image *dst);
int apply_long_exposure(const Image *src, Image *dst);
int apply_prism(const Image *src, Image *dst);
int apply_thin_film(const Image *src, Image *dst);
int apply_cyanotype(const Image *src, Image *dst);
int apply_photogravure(const Image *src, Image *dst);
int apply_diffraction(const Image *src, Image *dst);
int apply_night_vision(const Image *src, Image *dst);

#endif
