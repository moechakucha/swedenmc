#undef fopen
#undef remove
#undef rename

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>

#if defined(MC_MACOS9) && !defined(MAC9_CLANGD)
#include <Files.h>
#include <Errors.h>
#include <Processes.h>

void mc9_set_app_dir(void) {
    ProcessSerialNumber psn;
    ProcessInfoRec info;
    FSSpec appSpec;

    if (GetCurrentProcess(&psn) != noErr)
        return;

    memset(&info, 0, sizeof(info));
    memset(&appSpec, 0, sizeof(appSpec));
    info.processInfoLength = sizeof(info);
    info.processAppSpec = &appSpec;
    if (GetProcessInformation(&psn, &info) != noErr)
        return;

    HSetVol(NULL, appSpec.vRefNum, appSpec.parID);
}

static int mc9_hfs_path(const char *path, Str255 out) {
    const char *p;
    size_t i;
    size_t len;
    size_t n;

    if (path == NULL || path[0] == '\0' || out == NULL)
        return -1;

    if (strchr(path, ':') != NULL) {
        n = strlen(path);
        if (n > 255)
            return -1;
        out[0] = (unsigned char)n;
        memcpy(&out[1], path, n);
        return 0;
    }

    p = path;
    while (p[0] == '.' && p[1] == '/')
        p += 2;
    while (*p == '/')
        p++;

    n = strlen(p);
    while (n > 0 && p[n - 1] == '/')
        n--;

    if (n == 0 || (n == 1 && p[0] == '.')) {
        out[0] = 1;
        out[1] = ':';
        return 0;
    }

    if (n > 254)
        return -1;

    out[1] = ':';
    len = 1;
    for (i = 0; i < n; i++) {
        char c = p[i];
        if (c == '/') {
            if (out[len] == ':')
                continue;
            c = ':';
        }
        out[len + 1] = (unsigned char)c;
        len++;
    }
    out[0] = (unsigned char)len;
    return 0;
}

int mc9_hfs_path_c(const char *path, char *out, size_t outsz) {
    Str255 name;
    size_t n;

    if (out == NULL || outsz == 0)
        return -1;
    if (mc9_hfs_path(path, name) != 0)
        return -1;

    n = name[0];
    if (n + 1 > outsz)
        return -1;
    memcpy(out, &name[1], n);
    out[n] = '\0';
    return 0;
}

static int mc9_cinfo_p(const Str255 name, FSSpec *spec, CInfoPBRec *pb) {
    OSErr err;

    memset(pb, 0, sizeof(*pb));
    err = FSMakeFSSpec(0, 0, name, spec);
    if (err != noErr)
        return -1;

    pb->hFileInfo.ioVRefNum = spec->vRefNum;
    pb->hFileInfo.ioDirID = spec->parID;
    pb->hFileInfo.ioNamePtr = spec->name;
    pb->hFileInfo.ioFDirIndex = 0;

    err = PBGetCatInfoSync(pb);
    return err == noErr ? 0 : -1;
}

static int mc9_cinfo(const char *path, FSSpec *spec, CInfoPBRec *pb) {
    Str255 name;

    if (mc9_hfs_path(path, name) != 0)
        return -1;
    return mc9_cinfo_p(name, spec, pb);
}

static int mc9_resolve_dir_p(const Str255 name, short *vRef, long *dirID) {
    FSSpec spec;
    CInfoPBRec pb;

    if (name[0] == 1 && name[1] == ':')
        return HGetVol(NULL, vRef, dirID) == noErr ? 0 : -1;

    if (mc9_cinfo_p(name, &spec, &pb) != 0)
        return -1;
    if ((pb.hFileInfo.ioFlAttrib & kioFlAttribDirMask) == 0)
        return -1;

    *vRef = spec.vRefNum;
    *dirID = pb.dirInfo.ioDrDirID;
    return 0;
}

static int mc9_split_path(const Str255 name, Str255 parent, Str255 leaf) {
    int i;
    int last = -1;

    for (i = 1; i <= name[0]; i++) {
        if (name[i] == ':')
            last = i;
    }

    if (last < 1)
        return -1;

    parent[0] = (unsigned char)last;
    memcpy(&parent[1], &name[1], (size_t)last);

    leaf[0] = (unsigned char)(name[0] - last);
    if (leaf[0] == 0 || leaf[0] > 63)
        return -1;
    memcpy(&leaf[1], &name[last + 1], leaf[0]);
    return 0;
}


static int mc9_map_err(OSErr err) {
    if (err == dupFNErr)
        return EEXIST;
    if (err == fnfErr || err == dirNFErr)
        return ENOENT;
    if (err == wPrErr || err == fLckdErr)
        return EACCES;
    return EIO;
}

FILE *mc9_fopen(const char *path, const char *mode) {
    Str255 name;
    char cpath[256];
    size_t n;

    if (mc9_hfs_path(path, name) != 0) {
        errno = ENAMETOOLONG;
        return NULL;
    }

    n = name[0];
    memcpy(cpath, &name[1], n);
    cpath[n] = '\0';
    return fopen(cpath, mode);
}

int stat(const char *path, struct stat *buf) {
    FSSpec spec;
    CInfoPBRec pb;
    int isDir;
    unsigned long mtime;

    if (buf == NULL) {
        errno = EFAULT;
        return -1;
    }
    memset(buf, 0, sizeof(*buf));

    if (path == NULL || path[0] == '\0' || strcmp(path, ".") == 0) {
        short vRef;
        long dirID;
        if (HGetVol(NULL, &vRef, &dirID) != noErr) {
            errno = ENOENT;
            return -1;
        }
        buf->st_mode = S_IFDIR | 0755;
        buf->st_nlink = 1;
        return 0;
    }

    if (mc9_cinfo(path, &spec, &pb) != 0) {
        errno = ENOENT;
        return -1;
    }

    isDir = (pb.hFileInfo.ioFlAttrib & kioFlAttribDirMask) != 0;
    buf->st_mode = (mode_t)((isDir ? S_IFDIR : S_IFREG) | (isDir ? 0755 : 0644));
    buf->st_nlink = 1;
    buf->st_size = isDir ? 0 : pb.hFileInfo.ioFlLgLen;

    mtime = pb.hFileInfo.ioFlMdDat;
    if (mtime > 2082844800UL)
        mtime -= 2082844800UL;
    else
        mtime = 0;
    buf->st_mtime = (time_t)mtime;
    buf->st_atime = (time_t)mtime;
    buf->st_ctime = (time_t)mtime;
    return 0;
}

int access(const char *path, int mode) {
    struct stat st;
    (void)mode;
    return stat(path, &st);
}

int mkdir(const char *path, mode_t mode) {
    Str255 name;
    Str255 parent;
    Str255 leaf;
    FSSpec spec;
    short vRef;
    long dirID;
    long created;
    OSErr err;

    (void)mode;

    if (mc9_hfs_path(path, name) != 0) {
        errno = ENAMETOOLONG;
        return -1;
    }
    if (mc9_split_path(name, parent, leaf) != 0) {
        errno = EEXIST;
        return -1;
    }
    if (mc9_resolve_dir_p(parent, &vRef, &dirID) != 0) {
        errno = ENOENT;
        return -1;
    }

    spec.vRefNum = vRef;
    spec.parID = dirID;
    memcpy(spec.name, leaf, (size_t)leaf[0] + 1);

    err = FSpDirCreate(&spec, smSystemScript, &created);
    if (err != noErr) {
        errno = mc9_map_err(err);
        return -1;
    }
    return 0;
}

int rmdir(const char *path) {
    FSSpec spec;
    CInfoPBRec pb;
    OSErr err;

    if (mc9_cinfo(path, &spec, &pb) != 0) {
        errno = ENOENT;
        return -1;
    }
    if ((pb.hFileInfo.ioFlAttrib & kioFlAttribDirMask) == 0) {
        errno = ENOTDIR;
        return -1;
    }

    err = FSpDelete(&spec);
    if (err != noErr) {
        errno = mc9_map_err(err);
        return -1;
    }
    return 0;
}

int mc9_remove(const char *path) {
    FSSpec spec;
    CInfoPBRec pb;
    OSErr err;

    if (mc9_cinfo(path, &spec, &pb) != 0) {
        errno = ENOENT;
        return -1;
    }

    err = FSpDelete(&spec);
    if (err != noErr) {
        errno = mc9_map_err(err);
        return -1;
    }
    return 0;
}

int mc9_rename(const char *oldpath, const char *newpath) {
    Str255 oldName;
    Str255 newName;
    Str255 parent;
    Str255 leaf;
    FSSpec oldSpec;
    FSSpec newSpec;
    CInfoPBRec pb;
    short vRef;
    long dirID;
    OSErr err;

    if (mc9_hfs_path(oldpath, oldName) != 0 || mc9_hfs_path(newpath, newName) != 0) {
        errno = ENAMETOOLONG;
        return -1;
    }
    if (mc9_cinfo_p(oldName, &oldSpec, &pb) != 0) {
        errno = ENOENT;
        return -1;
    }
    if (mc9_split_path(newName, parent, leaf) != 0 ||
        mc9_resolve_dir_p(parent, &vRef, &dirID) != 0) {
        errno = ENOENT;
        return -1;
    }
    if (oldSpec.vRefNum != vRef) {
        errno = EXDEV;
        return -1;
    }

    newSpec.vRefNum = vRef;
    newSpec.parID = dirID;
    memcpy(newSpec.name, leaf, (size_t)leaf[0] + 1);

    if (oldSpec.parID == dirID) {
        err = FSpRename(&oldSpec, leaf);
    } else {
        CMovePBRec cm;
        memset(&cm, 0, sizeof(cm));
        cm.ioVRefNum = oldSpec.vRefNum;
        cm.ioNamePtr = oldSpec.name;
        cm.ioDirID = oldSpec.parID;
        cm.ioNewDirID = dirID;
        cm.ioNewName = leaf;
        err = PBCatMoveSync(&cm);
    }

    if (err == dupFNErr) {
        FSpDelete(&newSpec);
        if (oldSpec.parID == dirID) {
            err = FSpRename(&oldSpec, leaf);
        } else {
            CMovePBRec cm;
            memset(&cm, 0, sizeof(cm));
            cm.ioVRefNum = oldSpec.vRefNum;
            cm.ioNamePtr = oldSpec.name;
            cm.ioDirID = oldSpec.parID;
            cm.ioNewDirID = dirID;
            cm.ioNewName = leaf;
            err = PBCatMoveSync(&cm);
        }
    }
    if (err != noErr) {
        errno = mc9_map_err(err);
        return -1;
    }
    return 0;
}

#else

void mc9_set_app_dir(void) {}

int mc9_hfs_path_c(const char *path, char *out, size_t outsz) {
    size_t n;
    if (out == NULL || outsz == 0)
        return -1;
    n = path ? strlen(path) : 0;
    if (n + 1 > outsz)
        return -1;
    if (n)
        memcpy(out, path, n);
    out[n] = '\0';
    return 0;
}

FILE *mc9_fopen(const char *path, const char *mode) { return fopen(path, mode); }

int access(const char *path, int mode) {
    (void)path;
    (void)mode;
    errno = ENOENT;
    return -1;
}

int mkdir(const char *path, mode_t mode) {
    (void)path;
    (void)mode;
    errno = ENOSYS;
    return -1;
}

int rmdir(const char *path) {
    (void)path;
    errno = ENOSYS;
    return -1;
}

int mc9_remove(const char *path) {
    (void)path;
    errno = ENOSYS;
    return -1;
}

int mc9_rename(const char *oldpath, const char *newpath) {
    (void)oldpath;
    (void)newpath;
    errno = ENOSYS;
    return -1;
}

#endif
