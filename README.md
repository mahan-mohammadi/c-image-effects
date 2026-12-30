# C Image Effects

A beginner-friendly collection of **80 image processing and artistic post-processing filters** written from scratch in pure **C17** (no OpenCV, just `stb_image` and `stb_image_write`).

Each filter lives in its own small, readable `.c` file with comments explaining the math behind it — ideal for learning how image filters work under the hood.

---

## Original Sample Image

All previews below are generated directly by `image-effects` from `assets/sample.png`:

![Original sample image](assets/sample.png)

---

## Quick Start

### Build (with optional OpenMP)

CMake automatically detects **OpenMP** (`find_package(OpenMP)`) and links `OpenMP::OpenMP_C` when available. Safe independent outer row loops across 40 of the 80 filters are parallelized with `#pragma omp parallel for schedule(static)`; builds still succeed cleanly without OpenMP.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

To control the number of threads at runtime:

```bash
OMP_NUM_THREADS=4 ./build/image-effects assets/sample.png output/neon.png neon
```

### CLI Usage

```bash
# List all available filters
./build/image-effects --list

# Apply a single filter
./build/image-effects assets/sample.png output/neon.png neon

# Run all 80 filters at once into a folder
./build/image-effects assets/sample.png --all output
```

### Desktop GUI

A modern dark-theme desktop GUI (`gui/app.py`) wraps the compiled C binary directly with zero filter duplication.

![GUI Screenshot](docs/images/gui_screenshot.png)

**Dependencies:** `python3`, `tkinter`, and `pillow` (`pip install pillow`).

```bash
# Launch the GUI
python3 gui/app.py

# Or open directly with an image and filter selected
python3 gui/app.py --image assets/sample.png --filter neon
```

**Fast Preview vs. Full-Resolution Output:**
- **Preview (reduced-res, async, cached):** Selecting a filter downscales the input to ~420px wide (Lanczos), runs the C backend in a background thread so the UI stays responsive, and caches the result in memory by `(image_path, mtime, filter_name, preview_size)` for instant switching.
- **Full-Resolution Output:** Clicking **Apply Full Resolution & Save** runs the same filter on the original full-size image and writes it to disk.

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

### Analog & Film Photography

| Filter | Preview | What it does |
| :--- | :---: | :--- |
| **`redscale`** | ![redscale](docs/images/redscale.png) | Reversed-film warm red/amber color shift. |
| **`cross_process`** | ![cross_process](docs/images/cross_process.png) | E-6 in C-41 style split-tone curve & contrast. |
| **`halation`** | ![halation](docs/images/halation.png) | Red-orange glow around bright highlights. |
| **`expired_film`** | ![expired_film](docs/images/expired_film.png) | Faded blacks, color cast, grain & vignette. |
| **`double_exposure`** | ![double_exposure](docs/images/double_exposure.png) | Screen-blended shifted ghost exposure overlay. |
| **`infrared`** | ![infrared](docs/images/infrared.png) | False-color infrared foliage & dark sky swap. |
| **`light_leaks`** | ![light_leaks](docs/images/light_leaks.png) | Warm amber/crimson edge light-leak gradients. |

### Printmaking & Engraving

| Filter | Preview | What it does |
| :--- | :---: | :--- |
| **`ukiyoe`** | ![ukiyoe](docs/images/ukiyoe.png) | Japanese woodblock flat washes & bold ink outlines. |
| **`linocut`** | ![linocut](docs/images/linocut.png) | High-contrast carved linoleum relief print. |
| **`lithography`** | ![lithography](docs/images/lithography.png) | Grainy stone-print tonal wash with ink speckle. |
| **`stippling`** | ![stippling](docs/images/stippling.png) | Density-mapped ink dot stipple illustration. |
| **`risograph`** | ![risograph](docs/images/risograph.png) | Misregistered two-ink halftone stencil print. |
| **`mezzotint`** | ![mezzotint](docs/images/mezzotint.png) | Rocker-textured dark-to-light engraved grain. |

### Brushwork & Modernist Painting

| Filter | Preview | What it does |
| :--- | :---: | :--- |
| **`impasto`** | ![impasto](docs/images/impasto.png) | Thick relief paint texture lit along edge slopes. |
| **`palette_knife`** | ![palette_knife](docs/images/palette_knife.png) | Directional smeared flat paint knife strokes. |
| **`gouache`** | ![gouache](docs/images/gouache.png) | Opaque matte pigment wash with soft tonal steps. |
| **`cubism`** | ![cubism](docs/images/cubism.png) | Fragmented geometric facets with shifted sampling. |
| **`fauvism`** | ![fauvism](docs/images/fauvism.png) | Bold hyper-saturated expressionist color remapping. |
| **`dry_brush`** | ![dry_brush](docs/images/dry_brush.png) | Streaky bristle texture revealing paper underneath. |

### Glitch, Data & Signal Art

| Filter | Preview | What it does |
| :--- | :---: | :--- |
| **`datamosh`** | ![datamosh](docs/images/datamosh.png) | Simulated macroblock drag & I-frame smear. |
| **`video_feedback`** | ![video_feedback](docs/images/video_feedback.png) | Recursive zoomed & rotated echo trail blend. |
| **`chromatic_dispersion`** | ![chromatic_dispersion](docs/images/chromatic_dispersion.png) | Multi-tap prismatic RGB wavelength split. |
| **`pixel_sort`** | ![pixel_sort](docs/images/pixel_sort.png) | Row-wise luminance-sorted bright pixel streaks. |
| **`ascii_art`** | ![ascii_art](docs/images/ascii_art.png) | Block brightness rendered as crisp ASCII glyphs. |
| **`dithering`** | ![dithering](docs/images/dithering.png) | Floyd-Steinberg / ordered error-diffusion dither. |
| **`databend`** | ![databend](docs/images/databend.png) | Raw byte-level corruption & echo scan artifacts. |
| **`moire`** | ![moire](docs/images/moire.png) | Overlapping sine-grid interference fringe pattern. |

### Mathematical & Generative Art

| Filter | Preview | What it does |
| :--- | :---: | :--- |
| **`voronoi_stippling`** | ![voronoi_stippling](docs/images/voronoi_stippling.png) | Luminance-weighted Voronoi dot stippling. |
| **`reaction_diffusion`** | ![reaction_diffusion](docs/images/reaction_diffusion.png) | Gray-Scott Turing pattern modulated by image. |
| **`flow_field`** | ![flow_field](docs/images/flow_field.png) | Streamlines traced through a procedural vector field. |
| **`voronoi_mosaic`** | ![voronoi_mosaic](docs/images/voronoi_mosaic.png) | Jittered Voronoi tessellation filled with cell color. |
| **`fractal_flame`** | ![fractal_flame](docs/images/fractal_flame.png) | Iterative nonlinear flame warp blended over source. |
| **`contour_field`** | ![contour_field](docs/images/contour_field.png) | Topographic iso-luminance elevation contour lines. |
| **`quadtree`** | ![quadtree](docs/images/quadtree.png) | Recursive variance-driven quadtree block subdivision. |

### Optical, Lens & Physics

| Filter | Preview | What it does |
| :--- | :---: | :--- |
| **`tilt_shift`** | ![tilt_shift](docs/images/tilt_shift.png) | Miniature-effect selective horizontal focus band. |
| **`anamorphic`** | ![anamorphic](docs/images/anamorphic.png) | Wide horizontal cyan lens flare streak on highlights. |
| **`long_exposure`** | ![long_exposure](docs/images/long_exposure.png) | Directional motion-blur light-trail smoothing. |
| **`prism`** | ![prism](docs/images/prism.png) | Refracted multi-offset rainbow prism ghosting. |
| **`thin_film`** | ![thin_film](docs/images/thin_film.png) | Iridescent soap-bubble interference color sheen. |
| **`cyanotype`** | ![cyanotype](docs/images/cyanotype.png) | Prussian-blue iron-salt photographic contact print. |
| **`photogravure`** | ![photogravure](docs/images/photogravure.png) | Warm copper-plate etched sepia intaglio print. |
| **`diffraction`** | ![diffraction](docs/images/diffraction.png) | Starburst diffraction spikes radiating off highlights. |
| **`night_vision`** | ![night_vision](docs/images/night_vision.png) | Phosphor-green amplified grain & tube vignette. |

---

## Project Structure

```text
c-image-effects/
├── include/
│   ├── image.h        # Image struct, clamping & bilinear sampling helpers
│   ├── color.h        # Rec. 709 luminance & color linear interpolation
│   └── filters.h      # Function declarations for all 80 filters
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

GitHub Actions (`.github/workflows/release.yml`) builds Release binaries with OpenMP on **Linux** (`ubuntu-latest`) and **Windows** (`windows-latest`), runs a `--list` smoke test, and packages `image-effects`, `gui/app.py`, `README.md`, and `docs/FILTERS.md` into `.tar.gz` / `.zip` archives.

- Normal pushes and pull requests build and upload CI artifacts without publishing a release.
- Pushing a version tag publishes a GitHub Release automatically with generated release notes:

```bash
git tag v1.0.0 && git push --tags
```
