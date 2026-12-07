#include <time.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>
#include <errno.h>

#if defined(MC_MACOS9) && !defined(MAC9_CLANGD)
#include <Events.h>
#include <MacTypes.h>

extern void Microseconds(UnsignedWide *microTickCount);

static unsigned long long mac9_micros(void) {
    UnsignedWide uw;
    Microseconds(&uw);
    return ((unsigned long long)uw.hi << 32) | (unsigned long long)uw.lo;
}
#endif

int clock_gettime(clockid_t clock_id, struct timespec *tp) {
    (void)clock_id;
    if (!tp)
        return EINVAL;
#if defined(MC_MACOS9) && !defined(MAC9_CLANGD)
    {
        unsigned long long us = mac9_micros();
        tp->tv_sec = (time_t)(us / 1000000ULL);
        tp->tv_nsec = (long)((us % 1000000ULL) * 1000ULL);
        return 0;
    }
#else
    {
        struct timeval tv;
        if (gettimeofday(&tv, NULL) != 0)
            return -1;
        tp->tv_sec = tv.tv_sec;
        tp->tv_nsec = (long)tv.tv_usec * 1000L;
        return 0;
    }
#endif
}

#if defined(MC_MACOS9) && !defined(MAC9_CLANGD)
int gettimeofday(struct timeval *tp, void *tz) {
    unsigned long long us = mac9_micros();
    (void)tz;
    if (!tp)
        return EINVAL;
    tp->tv_sec = (time_t)(us / 1000000ULL);
    tp->tv_usec = (suseconds_t)(us % 1000000ULL);
    return 0;
}
#endif

int nanosleep(const struct timespec *rqtp, struct timespec *rmtp) {
    long long usec;
    if (!rqtp)
        return EINVAL;
    if (rqtp->tv_sec < 0 || rqtp->tv_nsec < 0 || rqtp->tv_nsec >= 1000000000L)
        return EINVAL;
    usec = (long long)rqtp->tv_sec * 1000000LL + (long long)rqtp->tv_nsec / 1000LL;
#if defined(MC_MACOS9) && !defined(MAC9_CLANGD)
    {
        unsigned long ticks = (unsigned long)((usec * 6015LL + 99999999LL) / 100000000LL);
        if (ticks == 0 && usec > 0)
            ticks = 1;
        if (ticks > 0)
            Delay((unsigned long)ticks, (unsigned long *)0);
    }
#else
    (void)usec;
#endif
    if (rmtp) {
        rmtp->tv_sec = 0;
        rmtp->tv_nsec = 0;
    }
    return 0;
}

int usleep(useconds_t usec) {
    struct timespec ts;
    ts.tv_sec = (time_t)(usec / 1000000u);
    ts.tv_nsec = (long)(usec % 1000000u) * 1000L;
    return nanosleep(&ts, NULL);
}

unsigned int sleep(unsigned int seconds) {
    struct timespec ts;
    ts.tv_sec = (time_t)seconds;
    ts.tv_nsec = 0;
    nanosleep(&ts, NULL);
    return 0;
}
