#define MINIZ_NO_TIME
#define MINIZ_NO_ARCHIVE_APIS
#define MINIZ_NO_ARCHIVE_WRITING_APIS

#include <zlib.h>
#include "../../lib/bimg/3rdparty/tinyexr/deps/miniz/miniz.c"

gzFile gzopen(const char *path, const char *mode) {
    (void)path;
    (void)mode;
    return NULL;
}

int gzread(gzFile file, void *buf, unsigned len) {
    (void)file;
    (void)buf;
    (void)len;
    return -1;
}

int gzclose(gzFile file) {
    (void)file;
    return 0;
}
