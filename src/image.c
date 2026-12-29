#include "image.h"

#include <stdlib.h>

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

    stbi_image_free(img->data);
    free(img);
}
