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

---

## 10. Analog & Film Photography

### `redscale` — [src/filters/redscale.c](../src/filters/redscale.c)
![redscale](images/redscale.png)
Simulates loading color negative film backwards so light passes through the red layer first, producing warm red and amber tones.

### `cross_process` — [src/filters/cross_process.c](../src/filters/cross_process.c)
![cross_process](images/cross_process.png)
Mimics developing slide film (E-6) in C-41 chemistry with per-channel S-curves and split-toned shadows/highlights.

### `halation` — [src/filters/halation.c](../src/filters/halation.c)
![halation](images/halation.png)
Extracts bright highlights and adds a soft red-orange scatter glow around them, like light bouncing off the film base.

### `expired_film` — [src/filters/expired_film.c](../src/filters/expired_film.c)
![expired_film](images/expired_film.png)
Lifts blacks, adds a faded color cast, deterministic film grain, and a subtle vignette.

### `double_exposure` — [src/filters/double_exposure.c](../src/filters/double_exposure.c)
![double_exposure](images/double_exposure.png)
Blends a shifted ghost copy of the image over itself using a photographic screen blend.

### `infrared` — [src/filters/infrared.c](../src/filters/infrared.c)
![infrared](images/infrared.png)
False-color infrared look that darkens skies and pushes bright foliage into surreal pink/white tones.

### `light_leaks` — [src/filters/light_leaks.c](../src/filters/light_leaks.png)
![light_leaks](images/light_leaks.png)
Overlays warm amber and crimson radial edge gradients to simulate unsealed analog camera backs.

---

## 11. Printmaking & Engraving

### `ukiyoe` — [src/filters/ukiyoe.c](../src/filters/ukiyoe.c)
![ukiyoe](images/ukiyoe.png)
Posterizes flat pigment washes and overlays bold ink outlines inspired by Japanese woodblock prints.

### `linocut` — [src/filters/linocut.c](../src/filters/linocut.c)
![linocut](images/linocut.png)
High-contrast carved linoleum relief print separating ink and paper tones.

### `lithography` — [src/filters/lithography.c](../src/filters/lithography.c)
![lithography](images/lithography.png)
Grainy stone-print tonal wash with speckled ink texture.

### `stippling` — [src/filters/stippling.c](../src/filters/stippling.c)
![stippling](images/stippling.png)
Maps local darkness to the density of fine ink stipple dots on paper.

### `risograph` — [src/filters/risograph.c](../src/filters/risograph.c)
![risograph](images/risograph.png)
Two-ink halftone stencil print with slight layer misregistration.

### `mezzotint` — [src/filters/mezzotint.c](../src/filters/mezzotint.c)
![mezzotint](images/mezzotint.png)
Rocker-textured dark-to-light engraved tonal grain.

---

## 12. Brushwork & Modernist Painting

### `impasto` — [src/filters/impasto.c](../src/filters/impasto.c)
![impasto](images/impasto.png)
Creates thick relief paint texture by lighting the image along local luminance slopes.

### `palette_knife` — [src/filters/palette_knife.c](../src/filters/palette_knife.c)
![palette_knife](images/palette_knife.png)
Smears flat directional blocks of paint across the canvas like a steel palette knife.

### `gouache` — [src/filters/gouache.c](../src/filters/gouache.c)
![gouache](images/gouache.png)
Opaque matte pigment wash with softened tonal quantization.

### `cubism` — [src/filters/cubism.c](../src/filters/cubism.c)
![cubism](images/cubism.png)
Fragments the image into geometric facets sampled from slightly shifted perspectives.

### `fauvism` — [src/filters/fauvism.c](../src/filters/fauvism.png)
![fauvism](images/fauvism.png)
Bold, hyper-saturated expressionist color remapping inspired by early 20th-century Fauvist painters.

### `dry_brush` — [src/filters/dry_brush.c](../src/filters/dry_brush.c)
![dry_brush](images/dry_brush.png)
Streaky bristle strokes that let the underlying paper grain peek through.

---

## 13. Glitch, Data & Signal Art

### `datamosh` — [src/filters/datamosh.c](../src/filters/datamosh.c)
![datamosh](images/datamosh.png)
Simulates compressed-video macroblock dragging and I-frame smearing.

### `video_feedback` — [src/filters/video_feedback.c](../src/filters/video_feedback.png)
![video_feedback](images/video_feedback.png)
Recursive zoomed and rotated echo trails reminiscent of pointing a camcorder at a CRT.

### `chromatic_dispersion` — [src/filters/chromatic_dispersion.c](../src/filters/chromatic_dispersion.png)
![chromatic_dispersion](images/chromatic_dispersion.png)
Multi-tap prismatic wavelength split fanning RGB channels apart.

### `pixel_sort` — [src/filters/pixel_sort.c](../src/filters/pixel_sort.png)
![pixel_sort](images/pixel_sort.png)
Sorts bright horizontal pixel spans by luminance to create cascading streaks.

### `ascii_art` — [src/filters/ascii_art.c](../src/filters/ascii_art.png)
![ascii_art](images/ascii_art.png)
Renders block brightness levels as crisp ASCII bitmap glyphs.

### `dithering` — [src/filters/dithering.c](../src/filters/dithering.png)
![dithering](images/dithering.png)
Error-diffusion / ordered dithering to simulate limited retro color palettes.

### `databend` — [src/filters/databend.c](../src/filters/databend.png)
![databend](images/databend.png)
Raw byte-level corruption and echo scanline artifacts.

### `moire` — [src/filters/moire.c](../src/filters/moire.png)
![moire](images/moire.png)
Overlapping sinusoidal grids producing optical interference fringe patterns.

---

## 14. Mathematical & Generative Art

### `voronoi_stippling` — [src/filters/voronoi_stippling.c](../src/filters/voronoi_stippling.c)
![voronoi_stippling](images/voronoi_stippling.png)
Luminance-weighted Voronoi dot stippling.

### `reaction_diffusion` — [src/filters/reaction_diffusion.c](../src/filters/reaction_diffusion.png)
![reaction_diffusion](images/reaction_diffusion.png)
Gray-Scott Turing morphogenesis pattern modulated by the source image.

### `flow_field` — [src/filters/flow_field.c](../src/filters/flow_field.png)
![flow_field](images/flow_field.png)
Streamlines traced through a smooth procedural vector field.

### `voronoi_mosaic` — [src/filters/voronoi_mosaic.c](../src/filters/voronoi_mosaic.png)
![voronoi_mosaic](images/voronoi_mosaic.png)
Jittered Voronoi tessellation filled with each cell's average color.

### `fractal_flame` — [src/filters/fractal_flame.c](../src/filters/fractal_flame.png)
![fractal_flame](images/fractal_flame.png)
Iterative nonlinear flame warp blended over the source image.

### `contour_field` — [src/filters/contour_field.c](../src/filters/contour_field.png)
![contour_field](images/contour_field.png)
Topographic iso-luminance elevation contour lines.

### `quadtree` — [src/filters/quadtree.c](../src/filters/quadtree.png)
![quadtree](images/quadtree.png)
Recursive variance-driven quadtree subdivision producing detailed blocks where contrast is high.

---

## 15. Optical, Lens & Physics

### `tilt_shift` — [src/filters/tilt_shift.c](../src/filters/tilt_shift.png)
![tilt_shift](images/tilt_shift.png)
Miniature-effect selective horizontal focus band with blurred top and bottom.

### `anamorphic` — [src/filters/anamorphic.c](../src/filters/anamorphic.png)
![anamorphic](images/anamorphic.png)
Wide horizontal cyan lens flare streak radiating from bright highlights.

### `long_exposure` — [src/filters/long_exposure.c](../src/filters/long_exposure.png)
![long_exposure](images/long_exposure.png)
Directional motion-blur light-trail smoothing.

### `prism` — [src/filters/prism.c](../src/filters/prism.png)
![prism](images/prism.png)
Refracted multi-offset rainbow prism ghosting.

### `thin_film` — [src/filters/thin_film.c](../src/filters/thin_film.png)
![thin_film](images/thin_film.png)
Iridescent soap-bubble thin-film interference color sheen.

### `cyanotype` — [src/filters/cyanotype.c](../src/filters/cyanotype.png)
![cyanotype](images/cyanotype.png)
Prussian-blue iron-salt photographic contact print.

### `photogravure` — [src/filters/photogravure.c](../src/filters/photogravure.png)
![photogravure](images/photogravure.png)
Warm copper-plate etched sepia intaglio print.

### `diffraction` — [src/filters/diffraction.c](../src/filters/diffraction.png)
![diffraction](images/diffraction.png)
Starburst diffraction spikes radiating off bright highlights.

### `night_vision` — [src/filters/night_vision.c](../src/filters/night_vision.png)
![night_vision](images/night_vision.png)
Phosphor-green amplified luminance with grain and circular tube vignette.
