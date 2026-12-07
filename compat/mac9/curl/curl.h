#ifndef MAC9_CURL_CURL_H
#define MAC9_CURL_CURL_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void CURL;
typedef int CURLcode;
typedef int CURLINFO;
typedef int CURLoption;

struct curl_slist {
    char *data;
    struct curl_slist *next;
};

#define CURLE_OK 0
#define CURLE_FAILED_INIT 2

#define CURLOPT_URL 10002
#define CURLOPT_WRITEFUNCTION 20011
#define CURLOPT_WRITEDATA 10001
#define CURLOPT_POST 47
#define CURLOPT_POSTFIELDS 10015
#define CURLOPT_POSTFIELDSIZE 60
#define CURLOPT_HTTPHEADER 10023
#define CURLOPT_SSL_VERIFYPEER 64
#define CURLOPT_SSL_OPTIONS 216
#define CURLOPT_FOLLOWLOCATION 52
#define CURLOPT_CONNECTTIMEOUT 78
#define CURLOPT_TIMEOUT 13

#define CURLINFO_RESPONSE_CODE 0x200002

#define CURLSSLOPT_NATIVE_CA (1 << 4)

CURL *curl_easy_init(void);
void curl_easy_cleanup(CURL *curl);
CURLcode curl_easy_setopt(CURL *curl, CURLoption option, ...);
CURLcode curl_easy_perform(CURL *curl);
CURLcode curl_easy_getinfo(CURL *curl, CURLINFO info, ...);
char *curl_easy_escape(CURL *curl, const char *string, int length);
const char *curl_easy_strerror(CURLcode errornum);
void curl_free(void *ptr);
struct curl_slist *curl_slist_append(struct curl_slist *list, const char *string);
void curl_slist_free_all(struct curl_slist *list);
int curl_global_init(long flags);
void curl_global_cleanup(void);

#ifdef __cplusplus
}
#endif

#endif
