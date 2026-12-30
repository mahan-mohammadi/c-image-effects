# Filter Learning Guide

This guide walks through every filter in **C Image Effects**, grouped from the simplest pixel-by-pixel math up to multi-pass post-processing pipelines.

Every preview is generated from the original image:

![Original](../assets/sample.png)

---

## 1. Color & Point Filters

Point filters compute each output pixel using **only** the corresponding input pixel at `(x, y)`.

### `invert` — [src/filters/invert.c](../src/filters/invert.c)
![invert](images/invert.png)

Subtracts each color channel from `255` (`out = 255 - in`) while leaving alpha untouched.

### `grayscale` — [src/filters/grayscale.c](../src/filters/grayscale.c)
![grayscale](images/grayscale.png)

Uses **Rec. 709 luminance** weights because human eyes are most sensitive to green, then red, then blue:

```text
Y = 0.2126 * R + 0.7152 * G + 0.0722 * B
```

### `sepia` — [src/filters/sepia.c](../src/filters/sepia.c)
![sepia](images/sepia.png)

Applies a 3×3 color matrix to shift colors into warm vintage brown tones.

### `posterize` — [src/filters/posterize.c](../src/filters/posterize.c)
![posterize](images/posterize.png)

Quantizes each channel to 4 discrete intensity levels, turning smooth gradients into flat bands.

### `vignette` — [src/filters/vignette.c](../src/filters/vignette.c)
![vignette](images/vignette.png)

Measures each pixel's normalized distance `d` from the center and multiplies RGB by `1 - 0.85 * d²`.

---

## 2. Palette Mapping Filters

Palette filters compute luminance `lum` in `[0, 1]` and linearly interpolate between a curated list of color stops using `color_lerp()`.

### `thermal` — [src/filters/thermal.c](../src/filters/thermal.c)
![thermal](images/thermal.png)

Maps cold-to-hot brightness through: dark purple → blue → magenta → orange → pale yellow-white.

### `vaporwave` — [src/filters/vaporwave.c](../src/filters/vaporwave.c)
![vaporwave](images/vaporwave.png)

Blends each pixel toward a purple → hot pink → electric cyan palette and adds faint horizontal scanlines every 4 rows.

### `false_color` — [src/filters/false_color.c](../src/filters/false_color.c)
![false_color](images/false_color.png)

Maps luminance across the visible rainbow spectrum (blue → cyan → green → yellow → red).

---

## 3. Convolution & Spatial Filters

Spatial filters look at a **neighborhood** of surrounding pixels around `(x, y)`.

### `blur` — [src/filters/blur.c](../src/filters/blur.c)
![blur](images/blur.png)

Uses a **two-pass separable box blur** (horizontal pass into a temp buffer, then vertical pass).
This gives the same result as a 2D box blur in `O(r)` operations per pixel instead of `O(r²)`.

### `sharpen` — [src/filters/sharpen.c](../src/filters/sharpen.c)
![sharpen](images/sharpen.png)

Applies the classic 3×3 sharpening kernel:

```text
 0 -1  0
-1  5 -1
 0 -1  0
```

### `edge_detect` — [src/filters/edge_detect.c](../src/filters/edge_detect.c)
![edge_detect](images/edge_detect.png)

Computes horizontal (`Gx`) and vertical (`Gy`) brightness derivatives with the **Sobel operator**, then outputs the magnitude `sqrt(Gx² + Gy²)`.

### `emboss` — [src/filters/emboss.c](../src/filters/emboss.c)
![emboss](images/emboss.png)

Applies a directional relief kernel (`-2 -1 0 / -1 1 1 / 0 1 2`) plus a brightness offset (`+64`) to simulate raised metal/stone.

### `pixelate` — [src/filters/pixelate.c](../src/filters/pixelate.c)
![pixelate](images/pixelate.png)

Splits the image into `12×12` blocks, averages each block's RGBA color, and fills the entire block with that average.

---

## 4. Geometric Distortion Filters

Distortion filters remap `(x, y)` to a new floating-point source coordinate `(sx, sy)` and use **bilinear interpolation** (`image_sample_bilinear`) to keep edges smooth.

### `fisheye` — [src/filters/fisheye.c](../src/filters/fisheye.c)
![fisheye](images/fisheye.png)

Converts coordinates to normalized polar form `(r, theta)` and bends the radius with `r' = r^1.65`.

### `kaleidoscope` — [src/filters/kaleidoscope.c](../src/filters/kaleidoscope.c)
![kaleidoscope](images/kaleidoscope.png)

Folds the polar angle into 8 mirrored wedges around the image center.

### `heat_haze` — [src/filters/heat_haze.c](../src/filters/heat_haze.c)
![heat_haze](images/heat_haze.png)

Displaces `(x, y)` slightly using overlapping `sinf` and `cosf` waves to mimic shimmering hot air.

---

## 5. Retro & Post-Processing Effects

These combine multiple techniques from earlier sections into complete stylized looks.

### `crt` — [src/filters/crt.c](../src/filters/crt.c)
![crt](images/crt.png)

Combines subtle barrel curvature, alternating scanlines, an RGB phosphor triad mask, and a corner vignette.

### `vhs` — [src/filters/vhs.c](../src/filters/vhs.c)
![vhs](images/vhs.png)

Combines row tracking jitter, horizontal RGB chromatic aberration, scanlines, and deterministic analog noise.

### `neon` — [src/filters/neon.c](../src/filters/neon.c)
![neon](images/neon.png)

Runs Sobel edge detection and lights up edges with a horizontal cyan-to-magenta gradient over a dimmed base image.

### `bloom` — [src/filters/bloom.c](../src/filters/bloom.c)
![bloom](images/bloom.png)

A classic 3-step game-engine post-process:
1. **Bright-pass**: keep only pixels brighter than threshold `0.58`.
2. **Blur**: soften the bright-pass buffer with `apply_blur`.
3. **Additive blend**: add the glow back onto the original image.

### `glitch` — [src/filters/glitch.c](../src/filters/glitch.c)
![glitch](images/glitch.png)

Shifts horizontal bands left/right and splits the red, green, and blue channels apart.
