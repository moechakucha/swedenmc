#ifndef MAC9_ZLIB_H
#define MAC9_ZLIB_H

#include "../../lib/bimg/3rdparty/tinyexr/deps/miniz/miniz.h"

typedef void *gzFile;

gzFile gzopen(const char *path, const char *mode);
int gzread(gzFile file, void *buf, unsigned len);
int gzclose(gzFile file);

#endif
