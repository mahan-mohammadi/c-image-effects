#include <stdio.h>

#include "image.h"

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr,
            "Usage: %s <input> <output> [filter]\n",
            argv[0]);
        return 1;
    }

    Image *input = image_load(argv[1]);

    if (!input) {
        fprintf(stderr, "Failed to load: %s\n", argv[1]);
        return 1;
    }

    printf("Loaded: %dx%d (%d channels)\n",
        input->width,
        input->height,
        input->channels);

    /*
     * Filter dispatch will be implemented
     * as we learn each effect.
     */

    if (!image_save(input, argv[2])) {
        fprintf(stderr, "Failed to save output.\n");
        image_free(input);
        return 1;
    }

    printf("Saved: %s\n", argv[2]);

    image_free(input);
    return 0;
}
