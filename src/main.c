#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "image.h"
#include "filters.h"

typedef int (*FilterFn)(const Image *src, Image *dst);

typedef struct {
    const char *name;
    const char *category;
    const char *description;
    FilterFn    fn;
} FilterEntry;

static const FilterEntry FILTERS[] = {
    /* Color & Point */
    { "invert",       "Color",       "Invert RGB channels (negative image)",                 apply_invert },
    { "grayscale",    "Color",       "Rec. 709 luminance black-and-white",                   apply_grayscale },
    { "sepia",        "Color",       "Warm vintage brown-tone matrix",                       apply_sepia },
    { "posterize",    "Color",       "Quantize colors into flat poster bands",               apply_posterize },
    { "vignette",     "Color",       "Darken edges smoothly toward corners",                 apply_vignette },
    /* Palette Mapping */
    { "thermal",      "Palette",     "Map brightness to a heat-camera gradient",             apply_thermal },
    { "vaporwave",    "Palette",     "Purple/pink/cyan retro gradient with scanlines",       apply_vaporwave },
    { "false_color",  "Palette",     "Map luminance across the rainbow spectrum",            apply_false_color },
    /* Convolution & Spatial */
    { "blur",         "Spatial",     "Two-pass separable box blur (O(r) per pixel)",         apply_blur },
    { "sharpen",      "Spatial",     "3x3 convolution kernel that boosts local detail",      apply_sharpen },
    { "edge_detect",  "Spatial",     "Sobel gradient magnitude edge detector",               apply_edge_detect },
    { "emboss",       "Spatial",     "3D raised relief directional convolution",             apply_emboss },
    { "pixelate",     "Spatial",     "Average pixels into chunky mosaic blocks",             apply_pixelate },
    /* Geometric Distortion */
    { "fisheye",      "Distortion",  "Radial barrel lens warp with bilinear sampling",       apply_fisheye },
    { "kaleidoscope", "Distortion",  "8-segment polar symmetry mirror warp",                 apply_kaleidoscope },
    { "heat_haze",    "Distortion",  "Sine-wave rising hot air shimmer",                     apply_heat_haze },
    /* Retro & Post-Processing */
    { "crt",          "Retro/FX",    "Tube monitor curvature, scanlines & RGB mask",         apply_crt },
    { "vhs",          "Retro/FX",    "Analog tape jitter, chromatic shift & noise",          apply_vhs },
    { "neon",         "Retro/FX",    "Glowing cyan-to-magenta Sobel edges",                  apply_neon },
    { "bloom",        "Retro/FX",    "Bright-pass threshold + blur additive glow",           apply_bloom },
    { "glitch",       "Retro/FX",    "Digital band displacement with RGB channel split",     apply_glitch },
    /* Painting & Fine Art */
    { "oil_paint",    "Painting",    "Intensity-histogram painterly oil brush strokes",      apply_oil_paint },
    { "watercolor",   "Painting",    "Edge-preserving wash with pigment pooling & grain",    apply_watercolor },
    { "impressionism","Painting",    "Gradient-oriented elliptical brush dabs",              apply_impressionism },
    { "pastel",       "Painting",    "Soft chalk-white lift with directional paper grain",   apply_pastel },
    /* Printmaking & Darkroom */
    { "halftone",     "Print",       "Newspaper-style circular halftone dot screen",         apply_halftone },
    { "duotone",      "Print",       "Indigo-to-amber two-tone S-curve print",               apply_duotone },
    { "solarize",     "Print",       "Sabattier darkroom inversion above threshold 128",     apply_solarize },
    { "sketch",       "Print",       "Pencil sketch from Sobel luminance edges",             apply_sketch },
    /* Stylized Distortion */
    { "chromatic",    "Distortion",  "Radial RGB chromatic aberration lens fringe",          apply_chromatic },
    { "swirl",        "Distortion",  "Vortex twist around center with quadratic falloff",    apply_swirl },
    { "wave",         "Distortion",  "Sinusoidal horizontal and vertical ripple warp",       apply_wave },
    { "mirror",       "Distortion",  "Horizontal symmetry mirroring left half to right",     apply_mirror },
    /* Illustration & Mosaic */
    { "stained_glass","Mosaic",      "Voronoi cells with average color and dark lead lines", apply_stained_glass },
    { "mosaic",       "Mosaic",      "12x12 average-color tiles with subtle grout edges",    apply_mosaic },
    { "crosshatch",   "Mosaic",      "4-layer luminance-driven ink hatching on parchment",   apply_crosshatch },
    { "pointillism",  "Mosaic",      "Circular paint dabs over a softly washed canvas",      apply_pointillism },
};

static const size_t FILTER_COUNT = sizeof(FILTERS) / sizeof(FILTERS[0]);

static void print_filters(void)
{
    printf("Available filters (%zu):\n", FILTER_COUNT);
    for (size_t i = 0; i < FILTER_COUNT; ++i) {
        printf("  %-14s [%-10s] %s\n",
            FILTERS[i].name,
            FILTERS[i].category,
            FILTERS[i].description);
    }
}

static void print_usage(const char *prog)
{
    fprintf(stderr,
        "Usage:\n"
        "  %s <input> <output.png> <filter>\n"
        "  %s <input> --all <output-dir>\n"
        "  %s --list\n",
        prog, prog, prog);
}

static const FilterEntry *find_filter(const char *name)
{
    for (size_t i = 0; i < FILTER_COUNT; ++i) {
        if (strcmp(FILTERS[i].name, name) == 0)
            return &FILTERS[i];
    }
    return NULL;
}

static int run_single(const Image *input, const FilterEntry *filter, const char *output_path)
{
    Image output = { 0 };
    if (!filter->fn(input, &output)) {
        fprintf(stderr, "Filter '%s' failed.\n", filter->name);
        return 0;
    }

    int ok = image_save(&output, output_path);
    free(output.data);

    if (!ok) {
        fprintf(stderr, "Failed to save: %s\n", output_path);
        return 0;
    }

    printf("Saved [%s]: %s\n", filter->name, output_path);
    return 1;
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--list") == 0) {
        print_filters();
        return 0;
    }

    if (argc < 4) {
        print_usage(argv[0]);
        return 1;
    }

    Image *input = image_load(argv[1]);
    if (!input) {
        fprintf(stderr, "Failed to load: %s\n", argv[1]);
        return 1;
    }

    printf("Loaded: %dx%d (%d channels)\n", input->width, input->height, input->channels);

    int status = 0;

    if (strcmp(argv[2], "--all") == 0) {
        char path[1024];
        for (size_t i = 0; i < FILTER_COUNT; ++i) {
            snprintf(path, sizeof(path), "%s/%s.png", argv[3], FILTERS[i].name);
            if (!run_single(input, &FILTERS[i], path)) {
                status = 1;
                break;
            }
        }
    } else {
        const FilterEntry *filter = find_filter(argv[3]);
        if (!filter) {
            fprintf(stderr, "Unknown filter: '%s'\n\n", argv[3]);
            print_filters();
            status = 1;
        } else if (!run_single(input, filter, argv[2])) {
            status = 1;
        }
    }

    image_free(input);
    return status;
}
