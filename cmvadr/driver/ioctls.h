#pragma once

#include <ntddk.h>

#if !defined(CMVADR_PORTCLS)
#include <wdf.h>
#endif

// IOCTL function codes (LOCKED to match router)
// OPEN_STREAM = 0x801
// READ        = 0x802  (METHOD_OUT_DIRECT)
// GET_FORMAT  = 0x803

#define IOCTL_CMVADR_OPEN_STREAM CTL_CODE(FILE_DEVICE_UNKNOWN, 0x801, METHOD_BUFFERED,  FILE_READ_DATA)
#define IOCTL_CMVADR_READ        CTL_CODE(FILE_DEVICE_UNKNOWN, 0x802, METHOD_OUT_DIRECT, FILE_READ_DATA)
#define IOCTL_CMVADR_GET_FORMAT  CTL_CODE(FILE_DEVICE_UNKNOWN, 0x803, METHOD_BUFFERED,  FILE_READ_DATA)

#pragma pack(push, 1)

typedef struct _CMVADR_AUDIO_FORMAT {
    UINT32 SampleRate;
    UINT32 BitsPerSample;
    UINT32 Channels;
} CMVADR_AUDIO_FORMAT;

typedef struct _CMVADR_READ_REQUEST {
    UINT32 RequestedFrames;
} CMVADR_READ_REQUEST;

typedef struct _CMVADR_READ_RESPONSE {
    UINT32 FramesReturned;
    UCHAR  Data[1];
} CMVADR_READ_RESPONSE;

#pragma pack(pop)

// KMDF dispatch entrypoint (bind to a default I/O queue)
#if !defined(CMVADR_PORTCLS)
EVT_WDF_IO_QUEUE_IO_DEVICE_CONTROL CmvadrEvtIoDeviceControl;
#endif
