#ifndef MAC9_DIRENT_H
#define MAC9_DIRENT_H

#include <sys/types.h>

typedef struct MAC9DIR DIR;

struct dirent {
    char d_name[256];
};

DIR *opendir(const char *name);
struct dirent *readdir(DIR *dirp);
int closedir(DIR *dirp);
void rewinddir(DIR *dirp);
long telldir(DIR *dirp);
void seekdir(DIR *dirp, long loc);

#endif
