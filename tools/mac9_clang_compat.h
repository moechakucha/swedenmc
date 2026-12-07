/*
 * clangd-only compatibility preamble for the Classic Mac OS (PPC) target.
 *
 * Retro68's installed Universal Interfaces headers start with an MPW/GCC
 * specific `#if #cpu(powerpc)` block that Clang cannot parse.  Defining
 * __CONDITIONALMACROS__WRAP__ makes those headers skip the whole file, so we
 * provide the handful of compiler/target macros the headers would otherwise
 * define for us.
 *
 * This file is never used by the cross compiler itself; it is force-included
 * by build/mac9/compile_flags.txt for clangd.
 */
#pragma once

#define __CONDITIONALMACROS__WRAP__ 1
#define __CONDITIONALMACROS__ 1
#define SDL_platform_h_ 1

#define UNIVERSAL_INTERFACES_VERSION 0x0340

#define TARGET_CPU_PPC 1
#define TARGET_CPU_68K 0
#define TARGET_CPU_X86 0
#define TARGET_CPU_MIPS 0
#define TARGET_CPU_SPARC 0
#define TARGET_CPU_ALPHA 0

#define TARGET_OS_MAC 1
#define TARGET_OS_WIN32 0
#define TARGET_OS_UNIX 0

#define TARGET_API_MAC_OS8 1
#define TARGET_API_MAC_CARBON 0
#define TARGET_API_MAC_OSX 0

#define TARGET_RT_MAC_CFM 1
#define TARGET_RT_MAC_MACHO 0
#define TARGET_RT_MAC_68881 0
#define TARGET_RT_LITTLE_ENDIAN 0
#define TARGET_RT_BIG_ENDIAN 1

#define PRAGMA_IMPORT 0
#define PRAGMA_STRUCT_ALIGN 1
#define PRAGMA_ONCE 0
#define PRAGMA_STRUCT_PACK 0
#define PRAGMA_STRUCT_PACKPUSH 0
#define PRAGMA_ENUM_PACK 0
#define PRAGMA_ENUM_ALWAYSINT 0
#define PRAGMA_ENUM_OPTIONS 0

#define FUNCTION_PASCAL 0
#define FUNCTION_DECLSPEC 0
#define FUNCTION_WIN32CC 0

#define TYPE_LONGDOUBLE_IS_DOUBLE 1
#define TYPE_EXTENDED 0
#define TYPE_LONGLONG 1
#define TYPE_BOOL 1

#define __DEBUGGING__ 1

#define pascal
#define FOUR_CHAR_CODE(x) (x)

#define EXTERN_API(_type) extern _type
#define EXTERN_API_C(_type) extern _type
#define EXTERN_API_STDCALL(_type) extern _type
#define EXTERN_API_C_STDCALL(_type) extern _type

#define DEFINE_API(_type) _type
#define DEFINE_API_C(_type) _type
#define DEFINE_API_STDCALL(_type) _type
#define DEFINE_API_C_STDCALL(_type) _type

#define CALLBACK_API(_type, _name) _type(*_name)
#define CALLBACK_API_C(_type, _name) _type(*_name)
#define CALLBACK_API_STDCALL(_type, _name) _type(*_name)
#define CALLBACK_API_C_STDCALL(_type, _name) _type(*_name)
#define CALLBACK_API_REGISTER68K(_type, _name, _params) CALLBACK_API(_type, _name) _params

#define ONEWORDINLINE(w1)
#define TWOWORDINLINE(w1, w2)
#define THREEWORDINLINE(w1, w2, w3)
#define FOURWORDINLINE(w1, w2, w3, w4)
#define FIVEWORDINLINE(w1, w2, w3, w4, w5)
#define SIXWORDINLINE(w1, w2, w3, w4, w5, w6)
#define SEVENWORDINLINE(w1, w2, w3, w4, w5, w6, w7)
#define EIGHTWORDINLINE(w1, w2, w3, w4, w5, w6, w7, w8)
#define NINEWORDINLINE(w1, w2, w3, w4, w5, w6, w7, w8, w9)
#define TENWORDINLINE(w1, w2, w3, w4, w5, w6, w7, w8, w9, w10)
#define ELEVENWORDINLINE(w1, w2, w3, w4, w5, w6, w7, w8, w9, w10, w11)
#define TWELVEWORDINLINE(w1, w2, w3, w4, w5, w6, w7, w8, w9, w10, w11, w12)
#define THIRTEENWORDINLINE(w1, w2, w3, w4, w5, w6, w7, w8, w9, w10, w11, w12, w13)

/* Target traits the game and newlib look at. */
#define __ppc__ 1
#define __BIG_ENDIAN__ 1
#define __IEEE_BIG_ENDIAN 1
#define __MACOS9__ 1
#define MC_MACOS9 1
#define __MACOSCLASSIC__ 1

/* Missing in Retro68's shadowed Apple <Strings.h>; the port provides it. */
int strcasecmp(const char *, const char *);

#include "mac9_compat.h"
