#include <minizip/unzip.h>
#include <stddef.h>

unzFile unzOpen(const char *path) {
    (void)path;
    return NULL;
}

int unzClose(unzFile file) {
    (void)file;
    return UNZ_OK;
}

int unzLocateFile(unzFile file, const char *filename, int caseSensitive) {
    (void)file;
    (void)filename;
    (void)caseSensitive;
    return UNZ_END_OF_LIST_OF_FILE;
}

int unzOpenCurrentFile(unzFile file) {
    (void)file;
    return UNZ_ERRNO;
}

int unzCloseCurrentFile(unzFile file) {
    (void)file;
    return UNZ_OK;
}

int unzGetCurrentFileInfo(unzFile file, unz_file_info *info, char *filename,
                          unsigned long filename_size, void *extra, unsigned long extra_size,
                          char *comment, unsigned long comment_size) {
    (void)file;
    (void)filename;
    (void)filename_size;
    (void)extra;
    (void)extra_size;
    (void)comment;
    (void)comment_size;
    if (info)
        info->uncompressed_size = 0;
    return UNZ_ERRNO;
}

int unzReadCurrentFile(unzFile file, void *buf, unsigned len) {
    (void)file;
    (void)buf;
    (void)len;
    return UNZ_ERRNO;
}
