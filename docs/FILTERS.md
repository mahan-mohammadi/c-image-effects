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

---

## 6. Painting & Fine Art

These filters turn photographs into painterly media using neighborhoods, gradients, and brush dabs.

### `oil_paint` — [src/filters/oil_paint.c](../src/filters/oil_paint.c)
![oil_paint](images/oil_paint.png)

Groups neighboring pixels (radius 3) into a 20-bin intensity histogram and averages the dominant local tone for thick, painterly brush strokes.

### `watercolor` — [src/filters/watercolor.c](../src/filters/watercolor.c)
![watercolor](images/watercolor.png)

Uses an edge-preserving bilateral-style wash with a gentle saturation boost, luminance-gradient pigment pooling, and subtle paper grain.

### `impressionism` — [src/filters/impressionism.c](../src/filters/impressionism.c)
![impressionism](images/impressionism.png)

Places jittered elliptical brush dabs oriented perpendicular to local luminance gradients, with subtle color variation and soft `color_lerp` blending.

### `pastel` — [src/filters/pastel.c](../src/filters/pastel.c)
![pastel](images/pastel.png)

Combines a soft box-blurred base, mild desaturation, a warm chalk-white lift via `color_lerp`, and directional chalk paper grain.

---

## 7. Printmaking & Darkroom

Inspired by classic analog printmaking and darkroom processes.

### `halftone` — [src/filters/halftone.c](../src/filters/halftone.c)
![halftone](images/halftone.png)

Simulates a newspaper-style circular halftone dot screen using 6×6 cell luminance and anti-aliased ink dots on warm paper.

### `duotone` — [src/filters/duotone.c](../src/filters/duotone.c)
![duotone](images/duotone.png)

Maps Rec. 709 luminance (with an S-curve contrast adjustment) from deep indigo shadows to warm amber highlights.

### `solarize` — [src/filters/solarize.c](../src/filters/solarize.c)
![solarize](images/solarize.png)

Recreates the Sabattier darkroom effect by inverting RGB channels above threshold `128` while preserving alpha.

### `sketch` — [src/filters/sketch.c](../src/filters/sketch.c)
![sketch](images/sketch.png)

Runs a 3×3 Sobel edge detector on luminance, mapping flat areas to bright paper and strong edges to dark graphite.

---

## 8. Stylized Distortion & Symmetry

More coordinate-remapping effects using bilinear interpolation (`image_sample_bilinear`).

### `chromatic` — [src/filters/chromatic.c](../src/filters/chromatic.c)
![chromatic](images/chromatic.png)

Radial chromatic aberration that shifts the red channel outward and the blue channel inward from the image center.

### `swirl` — [src/filters/swirl.c](../src/filters/swirl.c)
![swirl](images/swirl.png)

Twists pixels into a vortex around the image center using a quadratic falloff angle.

### `wave` — [src/filters/wave.c](../src/filters/wave.c)
![wave](images/wave.png)

Applies sinusoidal horizontal and vertical ripple distortion across the image.

### `mirror` — [src/filters/mirror.c](../src/filters/mirror.c)
![mirror](images/mirror.png)

Creates horizontal symmetry by mirroring the left half of the image onto the right half.

---

## 9. Illustration & Mosaic

Geometric tessellations and ink/dot illustration techniques.

### `stained_glass` — [src/filters/stained_glass.c](../src/filters/stained_glass.c)
![stained_glass](images/stained_glass.png)

Partitions the image into deterministic Voronoi cells filled with each cell's average color, separated by dark lead came borders where `d2 - d1` is small.

### `mosaic` — [src/filters/mosaic.c](../src/filters/mosaic.c)
![mosaic](images/mosaic.png)

Divides the image into non-overlapping `12×12` square tiles filled with their average RGBA color and subtle grout edges.

### `crosshatch` — [src/filters/crosshatch.c](../src/filters/crosshatch.c)
![crosshatch](images/crosshatch.png)

Uses Rec. 709 luminance to layer up to 4 directions of ink hatching strokes blended onto warm parchment paper.

### `pointillism` — [src/filters/pointillism.c](../src/filters/pointillism.c)
![pointillism](images/pointillism.png)

Scatters deterministic `xorshift32` circular paint dabs (radius 2–5) sampled from the source image over a softly washed canvas base.
