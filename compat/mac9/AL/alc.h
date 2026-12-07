#ifndef AL_ALC_H
#define AL_ALC_H

#ifdef __cplusplus
extern "C" {
#endif

typedef char ALCchar;
typedef char ALCboolean;
typedef int ALCint;
typedef int ALCenum;
typedef void ALCvoid;

typedef struct ALCdevice ALCdevice;
typedef struct ALCcontext ALCcontext;

#define ALC_FALSE 0
#define ALC_TRUE 1
#define ALC_DEFAULT_DEVICE_SPECIFIER 0x1005
#define ALC_DEVICE_SPECIFIER 0x1006

ALCdevice *alcOpenDevice(const ALCchar *devicename);
void alcCloseDevice(ALCdevice *device);
ALCcontext *alcCreateContext(ALCdevice *device, const ALCint *attrlist);
void alcDestroyContext(ALCcontext *context);
ALCboolean alcMakeContextCurrent(ALCcontext *context);
ALCcontext *alcGetCurrentContext(void);
ALCdevice *alcGetContextsDevice(ALCcontext *context);

#ifdef __cplusplus
}
#endif

#endif
