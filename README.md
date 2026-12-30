# C Image Effects

A beginner-friendly collection of **37 image processing and artistic post-processing filters** written from scratch in pure **C17** (no OpenCV, just `stb_image` and `stb_image_write`).

Each filter lives in its own small, readable `.c` file with comments explaining the math behind it — ideal for learning how image filters work under the hood.

---

## Original Sample Image

All previews below are generated directly by `image-effects` from `assets/sample.png`:

![Original sample image](assets/sample.png)

---

## Quick Start

### Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

### Usage

```bash
# List all available filters
./build/image-effects --list

# Apply a single filter
./build/image-effects assets/sample.png output/neon.png neon

# Run all 37 filters at once into a folder
./build/image-effects assets/sample.png --all output
```

---

## Filter Gallery

Want to learn **how** each effect works step by step (with code pointers and math formulas)?
See the full learning guide in **[docs/FILTERS.md](docs/FILTERS.md)**.

### Color & Point Filters

| Filter | Preview | What it does |
| :--- | :---: | :--- |
| **`invert`** | ![invert](docs/images/invert.png) | Replaces each RGB channel with `255 - value`. |
| **`grayscale`** | ![grayscale](docs/images/grayscale.png) | Rec. 709 perceived brightness black-and-white. |
| **`sepia`** | ![sepia](docs/images/sepia.png) | Warm vintage brown-tone color matrix. |
| **`posterize`** | ![posterize](docs/images/posterize.png) | Quantizes colors into flat poster bands. |
| **`vignette`** | ![vignette](docs/images/vignette.png) | Smoothly darkens edges toward the corners. |

### Palette Mapping

| Filter | Preview | What it does |
| :--- | :---: | :--- |
| **`thermal`** | ![thermal](docs/images/thermal.png) | Heat-camera color gradient from purple to yellow-white. |
| **`vaporwave`** | ![vaporwave](docs/images/vaporwave.png) | Purple/pink/cyan gradient with subtle scanlines. |
| **`false_color`** | ![false_color](docs/images/false_color.png) | Maps brightness across the rainbow spectrum. |

### Convolution & Spatial Filters

| Filter | Preview | What it does |
| :--- | :---: | :--- |
| **`blur`** | ![blur](docs/images/blur.png) | Two-pass separable box blur (`O(r)` per pixel). |
| **`sharpen`** | ![sharpen](docs/images/sharpen.png) | 3×3 convolution kernel boosting local detail. |
| **`edge_detect`** | ![edge_detect](docs/images/edge_detect.png) | Sobel gradient magnitude edge detector. |
| **`emboss`** | ![emboss](docs/images/emboss.png) | Directional 3D raised relief convolution. |
| **`pixelate`** | ![pixelate](docs/images/pixelate.png) | Averages square blocks into chunky mosaic tiles. |

### Geometric Distortion

| Filter | Preview | What it does |
| :--- | :---: | :--- |
| **`fisheye`** | ![fisheye](docs/images/fisheye.png) | Radial barrel warp with bilinear interpolation. |
| **`kaleidoscope`** | ![kaleidoscope](docs/images/kaleidoscope.png) | 8-segment polar symmetry mirror warp. |
| **`heat_haze`** | ![heat_haze](docs/images/heat_haze.png) | Sine-wave rising hot air shimmer. |

### Retro & Post-Processing Effects

| Filter | Preview | What it does |
| :--- | :---: | :--- |
| **`crt`** | ![crt](docs/images/crt.png) | Tube monitor curvature, scanlines & RGB shadow mask. |
| **`vhs`** | ![vhs](docs/images/vhs.png) | Analog tape jitter, chromatic aberration & noise. |
| **`neon`** | ![neon](docs/images/neon.png) | Glowing cyan-to-magenta Sobel edges. |
| **`bloom`** | ![bloom](docs/images/bloom.png) | Bright-pass threshold + blur additive glow. |
| **`glitch`** | ![glitch](docs/images/glitch.png) | Digital band displacement with RGB channel split. |

### Painting & Fine Art

| Filter | Preview | What it does |
| :--- | :---: | :--- |
| **`oil_paint`** | ![oil_paint](docs/images/oil_paint.png) | Intensity-histogram painterly oil brush strokes. |
| **`watercolor`** | ![watercolor](docs/images/watercolor.png) | Edge-preserving wash with pigment pooling & paper grain. |
| **`impressionism`** | ![impressionism](docs/images/impressionism.png) | Gradient-oriented elliptical brush dabs with soft blending. |
| **`pastel`** | ![pastel](docs/images/pastel.png) | Soft chalk-white lift with directional paper grain. |

### Printmaking & Darkroom

| Filter | Preview | What it does |
| :--- | :---: | :--- |
| **`halftone`** | ![halftone](docs/images/halftone.png) | Newspaper-style circular halftone dot screen on warm paper. |
| **`duotone`** | ![duotone](docs/images/duotone.png) | Two-tone print from deep indigo shadows to warm amber highlights. |
| **`solarize`** | ![solarize](docs/images/solarize.png) | Sabattier darkroom effect inverting channels above threshold 128. |
| **`sketch`** | ![sketch](docs/images/sketch.png) | Pencil sketch from Sobel luminance edges. |

### Stylized Distortion & Symmetry

| Filter | Preview | What it does |
| :--- | :---: | :--- |
| **`chromatic`** | ![chromatic](docs/images/chromatic.png) | Radial RGB chromatic aberration lens fringe. |
| **`swirl`** | ![swirl](docs/images/swirl.png) | Vortex twist around center with quadratic falloff. |
| **`wave`** | ![wave](docs/images/wave.png) | Sinusoidal horizontal and vertical ripple distortion. |
| **`mirror`** | ![mirror](docs/images/mirror.png) | Horizontal symmetry mirroring the left half onto the right. |

### Illustration & Mosaic

| Filter | Preview | What it does |
| :--- | :---: | :--- |
| **`stained_glass`** | ![stained_glass](docs/images/stained_glass.png) | Voronoi cells with average color and dark lead borders. |
| **`mosaic`** | ![mosaic](docs/images/mosaic.png) | 12×12 average-color tiles with subtle grout edges. |
| **`crosshatch`** | ![crosshatch](docs/images/crosshatch.png) | 4-layer luminance-driven ink hatching on parchment paper. |
| **`pointillism`** | ![pointillism](docs/images/pointillism.png) | Circular paint dabs over a softly washed canvas base. |

---

## Project Structure

```text
c-image-effects/
├── include/
│   ├── image.h        # Image struct, clamping & bilinear sampling helpers
│   ├── color.h        # Rec. 709 luminance & color linear interpolation
│   └── filters.h      # Function declarations for all 37 filters
├── src/
│   ├── main.c         # CLI & filter dispatch table
│   ├── image.c        # Image load/save (stb_image) & pixel helpers
│   └── filters/       # One self-contained .c file per filter
├── assets/
│   └── sample.png     # Synthetic test scene used for previews
├── docs/
│   ├── FILTERS.md     # Beginner-friendly learning guide
│   └── images/        # Rendered PNG shot of every filter
└── third_party/       # stb_image.h & stb_image_write.h
```

## Contributing a New Filter

1. Create `src/filters/my_filter.c` implementing `int apply_my_filter(const Image *src, Image *dst)`.
2. Declare it in `include/filters.h`.
3. Add it to `FILTER_SOURCES` in `CMakeLists.txt`.
4. Register it in the `FILTERS[]` table in `src/main.c`.
5. Rebuild and test with `./build/image-effects assets/sample.png output/my_filter.png my_filter`.

## Releases

GitHub Actions automatically builds and publishes packaged releases (Linux & Windows) whenever a version tag like `v1.0.0` is pushed.
