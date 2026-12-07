#include <dirent.h>
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#if defined(MC_MACOS9) && !defined(MAC9_CLANGD)
#include <Files.h>
#include <Errors.h>

struct MAC9DIR {
    short vRefNum;
    long dirID;
    long index;
    struct dirent entry;
};

static void mc9_c2p(const char *s, Str255 p) {
    size_t n = strlen(s);
    if (n > 255)
        n = 255;
    p[0] = (unsigned char)n;
    memcpy(&p[1], s, n);
}

static int mc9_dir_id(const char *path, short *vRef, long *dirID) {
    char hfs[256];
    Str255 name;
    FSSpec spec;
    CInfoPBRec pb;

    if (path == NULL || path[0] == '\0' || strcmp(path, ".") == 0)
        return HGetVol(NULL, vRef, dirID) == noErr ? 0 : -1;

    if (mc9_hfs_path_c(path, hfs, sizeof(hfs)) != 0)
        return -1;
    if (strcmp(hfs, ":") == 0)
        return HGetVol(NULL, vRef, dirID) == noErr ? 0 : -1;

    mc9_c2p(hfs, name);
    if (FSMakeFSSpec(0, 0, name, &spec) != noErr)
        return -1;

    memset(&pb, 0, sizeof(pb));
    pb.hFileInfo.ioVRefNum = spec.vRefNum;
    pb.hFileInfo.ioDirID = spec.parID;
    pb.hFileInfo.ioNamePtr = spec.name;
    pb.hFileInfo.ioFDirIndex = 0;
    if (PBGetCatInfoSync(&pb) != noErr)
        return -1;
    if ((pb.hFileInfo.ioFlAttrib & kioFlAttribDirMask) == 0)
        return -1;

    *vRef = spec.vRefNum;
    *dirID = pb.dirInfo.ioDrDirID;
    return 0;
}

DIR *opendir(const char *name) {
    struct MAC9DIR *d;
    short vRef;
    long dirID;

    if (mc9_dir_id(name, &vRef, &dirID) != 0) {
        errno = ENOTDIR;
        return NULL;
    }

    d = (struct MAC9DIR *)calloc(1, sizeof(*d));
    if (!d) {
        errno = ENOMEM;
        return NULL;
    }
    d->vRefNum = vRef;
    d->dirID = dirID;
    d->index = 1;
    return (DIR *)d;
}

struct dirent *readdir(DIR *dirp) {
    struct MAC9DIR *d = (struct MAC9DIR *)dirp;
    Str255 name;
    CInfoPBRec pb;
    size_t n;

    if (!d)
        return NULL;

    memset(&pb, 0, sizeof(pb));
    name[0] = 0;
    pb.hFileInfo.ioVRefNum = d->vRefNum;
    pb.hFileInfo.ioDirID = d->dirID;
    pb.hFileInfo.ioFDirIndex = (short)d->index;
    pb.hFileInfo.ioNamePtr = name;

    if (PBGetCatInfoSync(&pb) != noErr)
        return NULL;

    d->index++;

    n = name[0];
    if (n > sizeof(d->entry.d_name) - 1)
        n = sizeof(d->entry.d_name) - 1;
    memcpy(d->entry.d_name, &name[1], n);
    d->entry.d_name[n] = '\0';
    return &d->entry;
}

int closedir(DIR *dirp) {
    free(dirp);
    return 0;
}

void rewinddir(DIR *dirp) {
    struct MAC9DIR *d = (struct MAC9DIR *)dirp;
    if (d)
        d->index = 1;
}

long telldir(DIR *dirp) {
    struct MAC9DIR *d = (struct MAC9DIR *)dirp;
    return d ? d->index : 0;
}

void seekdir(DIR *dirp, long loc) {
    struct MAC9DIR *d = (struct MAC9DIR *)dirp;
    if (d && loc >= 1)
        d->index = loc;
}

#else

DIR *opendir(const char *name) {
    (void)name;
    errno = ENOTDIR;
    return NULL;
}

struct dirent *readdir(DIR *dirp) {
    (void)dirp;
    return NULL;
}

int closedir(DIR *dirp) {
    (void)dirp;
    return 0;
}

void rewinddir(DIR *dirp) { (void)dirp; }

long telldir(DIR *dirp) {
    (void)dirp;
    return 0;
}

void seekdir(DIR *dirp, long loc) {
    (void)dirp;
    (void)loc;
}

#endif
