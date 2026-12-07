#include <curl/curl.h>
#include <stdlib.h>

CURL *curl_easy_init(void) { return NULL; }

void curl_easy_cleanup(CURL *curl) { (void)curl; }

CURLcode curl_easy_setopt(CURL *curl, CURLoption option, ...) {
    (void)curl;
    (void)option;
    return CURLE_FAILED_INIT;
}

CURLcode curl_easy_perform(CURL *curl) {
    (void)curl;
    return CURLE_FAILED_INIT;
}

CURLcode curl_easy_getinfo(CURL *curl, CURLINFO info, ...) {
    (void)curl;
    (void)info;
    return CURLE_FAILED_INIT;
}

char *curl_easy_escape(CURL *curl, const char *string, int length) {
    (void)curl;
    (void)string;
    (void)length;
    return NULL;
}

const char *curl_easy_strerror(CURLcode errornum) {
    (void)errornum;
    return "network unavailable";
}

void curl_free(void *ptr) { free(ptr); }

struct curl_slist *curl_slist_append(struct curl_slist *list, const char *string) {
    (void)list;
    (void)string;
    return NULL;
}

void curl_slist_free_all(struct curl_slist *list) { (void)list; }

int curl_global_init(long flags) {
    (void)flags;
    return CURLE_OK;
}

void curl_global_cleanup(void) {}
