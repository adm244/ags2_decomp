int wloadsprites(void *data, void *dest, int max_sprites, int *sprite_data) {
    int handle = 0;
    int num_sprites = 0;
    int width = 0;
    int height = 0;
    int offset = 0;
    int sprite_index = 0;
    int temp = 0;

    handle = /* unresolved external at 0x2d2f4 */("rb", data);
    if (handle == 0) {
        return -1;
    }

    num_sprites = getshort(handle);
    if (num_sprites < 0 | num_sprites > 4) {
        return -1;
    }

    if (num_sprites == 4) {
        temp = getshort(handle);
    } else {
        temp = 0xc8;
    }

    for (offset = 0; offset <= 0xff; offset++) {
        /* unresolved external at 0x9447c */(handle, 1, 0xd, &temp);
        if (offset >= temp) {
            break;
        }
        /* unresolved external at 0x9447c */(handle, 1, 3, (char *)dest + offset * 4);
    }

    if (num_sprites >= max_sprites) {
        return -1;
    }

    while (sprite_index < temp) {
        width = getshort(handle);
        if (width == 0) {
            sprite_data[sprite_index] = 0;
            /* unresolved external at 0x94654 */(handle);
            if (handle != 0) {
                continue;
            }
        } else {
            /* unresolved external at 0x94654 */(handle);
            if (handle != 0) {
                continue;
            }
        }

        if (sprite_index >= max_sprites) {
            continue;
        }

        height = getshort(handle);
        /* unresolved external at 0x47a28 */(width, height, sprite_data[sprite_index] * 8);
        sprite_data[sprite_index] = width * height;

        if (sprite_data[sprite_index] == 0) {
            /* unresolved external at 0x945a8 */(handle);
            return -1;
        }

        for (int i = 0; i < height; i++) {
            /* unresolved external at 0x9447c */(handle, 1, width * temp, (char *)dest + sprite_data[sprite_index] * 4 + i * 4);
        }

        sprite_index++;
    }

    return 0;
}
