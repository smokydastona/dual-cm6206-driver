#pragma once

// CMVADR IOCTL contract (ABI v1)
//
// Goal: single explicit ABI shared between CMVADR (kernel driver) and user-mode clients.
// This file is intentionally WDK-friendly but can also be included in user-mode tooling.
//
// Locked cross-repo contract:
// - Device paths: \\.\CMVADR_Game and \\.\CMVADR_Shaker
// - Function numbers: OPEN_STREAM=0x801, READ=0x802, GET_FORMAT=0x803
//
// Source of truth for the running implementation:
// - Driver: cmvadr/driver/ioctls.h
// - Router mirror: cm6206-app/cm6206_dual_router/VirtualAudioDriverIoctl.cs

#include <stdint.h>

// Provide minimal CTL_CODE pieces when included outside WDK headers.
#ifndef CTL_CODE
  #ifndef FILE_DEVICE_UNKNOWN
    #define FILE_DEVICE_UNKNOWN 0x00000022
  #endif
  #ifndef METHOD_BUFFERED
    #define METHOD_BUFFERED 0
  #endif
  #ifndef METHOD_OUT_DIRECT
    #define METHOD_OUT_DIRECT 2
  #endif
  #ifndef FILE_READ_DATA
    #define FILE_READ_DATA 0x0001
  #endif
  #define CTL_CODE(DeviceType, Function, Method, Access) \
    (((DeviceType) << 16) | ((Access) << 14) | ((Function) << 2) | (Method))
#endif

// Stable Win32 device paths
#define CMVADR_WIN32_PATH_GAME   "\\\\.\\CMVADR_Game"
#define CMVADR_WIN32_PATH_SHAKER "\\\\.\\CMVADR_Shaker"

// IOCTLs (LOCKED)
#define IOCTL_CMVADR_OPEN_STREAM CTL_CODE(FILE_DEVICE_UNKNOWN, 0x801, METHOD_BUFFERED,   FILE_READ_DATA)
#define IOCTL_CMVADR_READ        CTL_CODE(FILE_DEVICE_UNKNOWN, 0x802, METHOD_OUT_DIRECT, FILE_READ_DATA)
#define IOCTL_CMVADR_GET_FORMAT  CTL_CODE(FILE_DEVICE_UNKNOWN, 0x803, METHOD_BUFFERED,   FILE_READ_DATA)

#pragma pack(push, 1)

typedef struct _CMVADR_AUDIO_FORMAT {
    uint32_t SampleRate;
    uint32_t BitsPerSample;
    uint32_t Channels;
} CMVADR_AUDIO_FORMAT;

typedef struct _CMVADR_READ_REQUEST {
    uint32_t RequestedFrames;
} CMVADR_READ_REQUEST;

// Preferred response layout:
// - FramesReturned (uint32)
// - PCM payload immediately after
typedef struct _CMVADR_READ_RESPONSE_HEADER {
    uint32_t FramesReturned;
} CMVADR_READ_RESPONSE_HEADER;

#pragma pack(pop)
