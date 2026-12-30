#include "image.h"

#include <stdlib.h>
#include <string.h>
#include <math.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

Image *image_load(const char *filename)
{
    Image *img = malloc(sizeof(*img));
    if (!img)
        return NULL;

    img->data = stbi_load(
        filename,
        &img->width,
        &img->height,
        &img->channels,
        4
    );

    if (!img->data) {
        free(img);
        return NULL;
    }

    img->channels = 4;
    return img;
}

Image *image_create(int width, int height, int channels)
{
    if (width <= 0 || height <= 0 || channels <= 0)
        return NULL;

    Image *img = malloc(sizeof(*img));
    if (!img)
        return NULL;

    size_t size = (size_t)width * (size_t)height * (size_t)channels;
    img->data = calloc(size, 1);
    if (!img->data) {
        free(img);
        return NULL;
    }

    img->width = width;
    img->height = height;
    img->channels = channels;
    return img;
}

int image_alloc_like(const Image *src, Image *dst)
{
    if (!src || !src->data || !dst)
        return 0;

    size_t size = (size_t)src->width * (size_t)src->height * (size_t)src->channels;
    uint8_t *buf = malloc(size);
    if (!buf)
        return 0;

    dst->width = src->width;
    dst->height = src->height;
    dst->channels = src->channels;
    dst->data = buf;
    return 1;
}

int image_save(const Image *img, const char *filename)
{
    if (!img || !img->data)
        return 0;

    return stbi_write_png(
        filename,
        img->width,
        img->height,
        img->channels,
        img->data,
        img->width * img->channels
    );
}

void image_free(Image *img)
{
    if (!img)
        return;

    /* Works for both stbi_load and malloc/calloc buffers */
    stbi_image_free(img->data);
    free(img);
}

void image_get_pixel(const Image *img, int x, int y, uint8_t out[4])
{
    x = clamp_int(x, 0, img->width - 1);
    y = clamp_int(y, 0, img->height - 1);
    size_t idx = pixel_index(img, x, y);
    out[0] = img->data[idx + 0];
    out[1] = img->data[idx + 1];
    out[2] = img->data[idx + 2];
    out[3] = (img->channels >= 4) ? img->data[idx + 3] : 255;
}

void image_set_pixel(Image *img, int x, int y, const uint8_t px[4])
{
    if (x < 0 || x >= img->width || y < 0 || y >= img->height)
        return;
    size_t idx = pixel_index(img, x, y);
    img->data[idx + 0] = px[0];
    img->data[idx + 1] = px[1];
    img->data[idx + 2] = px[2];
    if (img->channels >= 4)
        img->data[idx + 3] = px[3];
}

void image_sample_bilinear(const Image *img, float x, float y, uint8_t out[4])
{
    x = clamp_float(x, 0.0f, (float)(img->width - 1));
    y = clamp_float(y, 0.0f, (float)(img->height - 1));

    int x0 = (int)floorf(x);
    int y0 = (int)floorf(y);
    int x1 = clamp_int(x0 + 1, 0, img->width - 1);
    int y1 = clamp_int(y0 + 1, 0, img->height - 1);

    float fx = x - (float)x0;
    float fy = y - (float)y0;

    uint8_t p00[4], p10[4], p01[4], p11[4];
    image_get_pixel(img, x0, y0, p00);
    image_get_pixel(img, x1, y0, p10);
    image_get_pixel(img, x0, y1, p01);
    image_get_pixel(img, x1, y1, p11);

    for (int c = 0; c < 4; ++c) {
        float top = p00[c] + (p10[c] - p00[c]) * fx;
        float bot = p01[c] + (p11[c] - p01[c]) * fx;
        out[c] = to_u8(top + (bot - top) * fy);
    }
}
