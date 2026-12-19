int fread(void *ptr, int size, int nmemb, void *stream) {
    char *dest = (char *)ptr;
    char *src = (char *)stream;
    int count = size * nmemb;
    int buffer_size = *(int *)((char *)stream + 0x14);
    int buffer_pos = *(int *)((char *)stream + 0x4);
    int is_text_mode = (*(char *)((char *)stream + 0x11) & 0x1) | 
                      (*(char *)((char *)*(int *)((char *)stream + 0x14) + 0x10C298) & 0x8);

    if (!is_text_mode) {
        if (count <= 0) {
            if (size == 0) return 0;
            return count;
        }

        while (count > 0) {
            int bytes_to_read = buffer_size;
            if (bytes_to_read > count) bytes_to_read = count;

            if (bytes_to_read > 0) {
                memcpy(dest, src, bytes_to_read);
                dest += bytes_to_read;
                src += bytes_to_read;
                count -= bytes_to_read;
            }

            if (count > 0) {
                int c = _filbuf(stream);
                if (c == -1) break;
                *dest++ = (char)c;
                count--;
            }
        }
    } else {
        while (count > 0) {
            int bytes_to_read = buffer_size;
            if (bytes_to_read > count) bytes_to_read = count;

            if (bytes_to_read > 0) {
                while (bytes_to_read > 0 && buffer_size > 0) {
                    int c = *(char *)buffer_pos;
                    buffer_pos++;
                    if (c == '\r') continue;
                    *dest++ = (char)c;
                    bytes_to_read--;
                    buffer_size--;
                }

                if (bytes_to_read > 0) {
                    int c = _filbuf(stream);
                    if (c == -1) break;
                    if (c == '\r') continue;
                    *dest++ = (char)c;
                    bytes_to_read--;
                }
            }

            if (bytes_to_read > 0) {
                while (bytes_to_read > 0) {
                    int c = *(char *)buffer_pos;
                    buffer_pos++;
                    if (c == '\r') continue;
                    *dest++ = (char)c;
                    bytes_to_read--;
                    buffer_size--;
                }
            }

            if (bytes_to_read > 0) {
                int c = _filbuf(stream);
                if (c == -1) break;
                if (c == '\r') continue;
                *dest++ = (char)c;
                bytes_to_read--;
            }
        }
    }

    if (size == 0) return 0;
    return (count + size - 1) / size;
}
