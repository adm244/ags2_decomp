#include <stdio.h>

int fputs(const char *str, FILE *stream) {
    int c;
    int buffer_size = 0;
    int flush_flag = 0;
    char *buffer_ptr;
    int buffer_left = 0;
    int newline_flag = 0;

    buffer_ptr = (char *)(stream->_ptr);
    buffer_left = stream->_cnt;
    flush_flag = (stream->_flag & 0x2);

    if (flush_flag) {
        stream->_flag &= ~0x2;
        stream->_ptr = buffer_ptr = (char *)(stream->_base);
        stream->_cnt = buffer_left = 0x4000;
    }

    while ((c = *str++) != 0) {
        if (c == '\n') {
            newline_flag = 0;
            if (!(stream->_flag & 0x1)) {
                if (stream->_cnt <= 0) {
                    _flsbuf('\n', stream);
                } else {
                    *buffer_ptr++ = '\n';
                    stream->_cnt--;
                }
                buffer_left--;
                if (buffer_left <= 0) {
                    _flsbuf('\n', stream);
                }
            }
            if (--stream->_cnt <= 0) {
                _flsbuf(c, stream);
            } else {
                *buffer_ptr++ = c;
            }
        } else {
            if (--stream->_cnt <= 0) {
                _flsbuf(c, stream);
            } else {
                *buffer_ptr++ = c;
            }
        }
        buffer_size = c;
    }

    if (flush_flag) {
        fflush(stream);
        stream->_flag |= 0x2;
        stream->_ptr = stream->_base;
        stream->_cnt = 0;
        buffer_left = 0;
    }

    return buffer_size;
}
