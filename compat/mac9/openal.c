#include <AL/al.h>
#include <AL/alc.h>
#include <stddef.h>

#define MAC9_AL_MAX_SOURCES 512
#define MAC9_AL_MAX_BUFFERS 1024

struct ALCdevice {
    int unused;
};

struct ALCcontext {
    int unused;
};

static struct ALCdevice s_device;
static struct ALCcontext s_context;
static ALCcontext *s_current;
static ALuint s_nextSource = 1;
static ALuint s_nextBuffer = 1;
static ALint s_sourceState[MAC9_AL_MAX_SOURCES];
static ALuint s_sourceBuffer[MAC9_AL_MAX_SOURCES];

static int mac9_al_valid_source(ALuint source) {
    return source > 0 && source < MAC9_AL_MAX_SOURCES;
}

void alGenBuffers(ALsizei n, ALuint *buffers) {
    ALsizei i;
    if (!buffers || n <= 0)
        return;
    for (i = 0; i < n; i++) {
        buffers[i] = s_nextBuffer++;
        if (s_nextBuffer >= MAC9_AL_MAX_BUFFERS)
            s_nextBuffer = 1;
    }
}

void alDeleteBuffers(ALsizei n, const ALuint *buffers) {
    (void)n;
    (void)buffers;
}

void alBufferData(ALuint buffer, ALenum format, const ALvoid *data, ALsizei size, ALsizei freq) {
    (void)buffer;
    (void)format;
    (void)data;
    (void)size;
    (void)freq;
}

void alGenSources(ALsizei n, ALuint *sources) {
    ALsizei i;
    if (!sources || n <= 0)
        return;
    for (i = 0; i < n; i++) {
        ALuint source = s_nextSource++;
        if (s_nextSource >= MAC9_AL_MAX_SOURCES)
            s_nextSource = 1;
        sources[i] = source;
        s_sourceState[source] = AL_STOPPED;
        s_sourceBuffer[source] = 0;
    }
}

void alDeleteSources(ALsizei n, const ALuint *sources) {
    ALsizei i;
    if (!sources)
        return;
    for (i = 0; i < n; i++) {
        if (mac9_al_valid_source(sources[i])) {
            s_sourceState[sources[i]] = AL_STOPPED;
            s_sourceBuffer[sources[i]] = 0;
        }
    }
}

void alSourcePlay(ALuint source) {
    if (mac9_al_valid_source(source))
        s_sourceState[source] = AL_PLAYING;
}

void alSourceStop(ALuint source) {
    if (mac9_al_valid_source(source))
        s_sourceState[source] = AL_STOPPED;
}

void alSourcePause(ALuint source) {
    if (mac9_al_valid_source(source))
        s_sourceState[source] = AL_PAUSED;
}

void alGetSourcei(ALuint source, ALenum param, ALint *value) {
    if (!value)
        return;
    if (!mac9_al_valid_source(source)) {
        *value = 0;
        return;
    }
    if (param == AL_SOURCE_STATE)
        *value = s_sourceState[source];
    else if (param == AL_BUFFER)
        *value = (ALint)s_sourceBuffer[source];
    else
        *value = 0;
}

void alGetSourcef(ALuint source, ALenum param, ALfloat *value) {
    (void)source;
    (void)param;
    if (value)
        *value = 0.0f;
}

void alSourcef(ALuint source, ALenum param, ALfloat value) {
    (void)source;
    (void)param;
    (void)value;
}

void alSourcei(ALuint source, ALenum param, ALint value) {
    if (mac9_al_valid_source(source) && param == AL_BUFFER)
        s_sourceBuffer[source] = (ALuint)value;
}

void alSource3f(ALuint source, ALenum param, ALfloat value1, ALfloat value2, ALfloat value3) {
    (void)source;
    (void)param;
    (void)value1;
    (void)value2;
    (void)value3;
}

void alListener3f(ALenum param, ALfloat value1, ALfloat value2, ALfloat value3) {
    (void)param;
    (void)value1;
    (void)value2;
    (void)value3;
}

void alListenerfv(ALenum param, const ALfloat *values) {
    (void)param;
    (void)values;
}

void alListenerf(ALenum param, ALfloat value) {
    (void)param;
    (void)value;
}

ALCdevice *alcOpenDevice(const ALCchar *devicename) {
    (void)devicename;
    return &s_device;
}

void alcCloseDevice(ALCdevice *device) { (void)device; }

ALCcontext *alcCreateContext(ALCdevice *device, const ALCint *attrlist) {
    (void)device;
    (void)attrlist;
    return &s_context;
}

void alcDestroyContext(ALCcontext *context) {
    if (s_current == context)
        s_current = NULL;
}

ALCboolean alcMakeContextCurrent(ALCcontext *context) {
    s_current = context;
    return ALC_TRUE;
}

ALCcontext *alcGetCurrentContext(void) { return s_current; }

ALCdevice *alcGetContextsDevice(ALCcontext *context) {
    (void)context;
    return &s_device;
}
