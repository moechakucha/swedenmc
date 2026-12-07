#ifndef MAC9_COMPAT_H
#define MAC9_COMPAT_H

#include <stddef.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

int strcasecmp(const char *s1, const char *s2);
int strncasecmp(const char *s1, const char *s2, size_t n);

FILE *mc9_fopen(const char *path, const char *mode);
int mc9_remove(const char *path);
int mc9_rename(const char *oldpath, const char *newpath);
int mc9_hfs_path_c(const char *path, char *out, size_t outsz);
void mc9_set_app_dir(void);

#ifdef __cplusplus
}
#endif

#define fopen mc9_fopen
#define remove mc9_remove
#define rename mc9_rename

#endif
