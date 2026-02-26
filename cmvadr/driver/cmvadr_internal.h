#pragma once

#include "common.h"
#include "ioctls.h"

// Minimal internal state shared between the control-device IOCTL path
// (\\.\CMVADR_Game / \\.\CMVADR_Shaker) and the WaveRT render miniports.

typedef struct _CMVADR_RING_BUFFER
{
    PUCHAR Buffer;
    ULONG  SizeBytes;
    ULONG  WritePos;
    ULONG  ReadPos;
    ULONG  BytesPerFrame;
    ULONG  CapacityFrames;
    ULONG  FramesAvailable;
    KSPIN_LOCK Lock;
} CMVADR_RING_BUFFER, *PCMVADR_RING_BUFFER;

__forceinline ULONG CmvadrRingAvailableBytes(_In_ const CMVADR_RING_BUFFER* rb)
{
    if (rb->BytesPerFrame == 0)
        return 0;
    return rb->FramesAvailable * rb->BytesPerFrame;
}

__forceinline VOID CmvadrRingInit(_Inout_ CMVADR_RING_BUFFER* rb, _In_ ULONG sizeBytes, _In_ ULONG bytesPerFrame)
{
    RtlZeroMemory(rb, sizeof(*rb));
    if (bytesPerFrame == 0)
        bytesPerFrame = 1;

    rb->BytesPerFrame = bytesPerFrame;

    // Force the backing store to be an integer number of frames.
    sizeBytes = (sizeBytes / bytesPerFrame) * bytesPerFrame;

    rb->SizeBytes = sizeBytes;
    rb->Buffer = (sizeBytes != 0) ? (PUCHAR)ExAllocatePoolWithTag(NonPagedPoolNx, sizeBytes, CMVADR_POOL_TAG) : NULL;
    rb->WritePos = 0;
    rb->ReadPos = 0;
    rb->CapacityFrames = (sizeBytes / bytesPerFrame);
    rb->FramesAvailable = 0;
    KeInitializeSpinLock(&rb->Lock);
}

__forceinline VOID CmvadrRingFree(_Inout_ CMVADR_RING_BUFFER* rb)
{
    if (rb->Buffer)
    {
        ExFreePoolWithTag(rb->Buffer, CMVADR_POOL_TAG);
        rb->Buffer = NULL;
    }
    rb->SizeBytes = 0;
    rb->WritePos = 0;
    rb->ReadPos = 0;
    rb->CapacityFrames = 0;
    rb->FramesAvailable = 0;
}

// NOTE: This is byte-wise for simplicity, but callers should always write/read
// multiples of BytesPerFrame.
__forceinline VOID CmvadrRingWrite(_Inout_ CMVADR_RING_BUFFER* rb, _In_reads_bytes_(byteCount) const UCHAR* data, _In_ ULONG byteCount)
{
    if (!rb->Buffer || rb->SizeBytes == 0) return;

    // Enforce frame alignment; drop any partial tail.
    if (rb->BytesPerFrame != 0)
        byteCount = (byteCount / rb->BytesPerFrame) * rb->BytesPerFrame;
    if (byteCount == 0)
        return;

    const ULONG bpf = rb->BytesPerFrame;
    const ULONG framesToWrite = (bpf != 0) ? (byteCount / bpf) : 0;
    if (framesToWrite == 0)
        return;

    KIRQL oldIrql;
    KeAcquireSpinLock(&rb->Lock, &oldIrql);

    for (ULONG frame = 0; frame < framesToWrite; frame++)
    {
        // If full, overwrite the oldest frame.
        if (rb->CapacityFrames != 0 && rb->FramesAvailable >= rb->CapacityFrames)
        {
            rb->ReadPos = (rb->ReadPos + bpf) % rb->SizeBytes;
            rb->FramesAvailable--;
        }

        const UCHAR* src = data + (frame * bpf);
        const ULONG tail = rb->SizeBytes - rb->WritePos;
        if (tail >= bpf)
        {
            RtlCopyMemory(rb->Buffer + rb->WritePos, src, bpf);
        }
        else
        {
            RtlCopyMemory(rb->Buffer + rb->WritePos, src, tail);
            RtlCopyMemory(rb->Buffer, src + tail, bpf - tail);
        }

        rb->WritePos = (rb->WritePos + bpf) % rb->SizeBytes;
        rb->FramesAvailable++;
    }

    KeReleaseSpinLock(&rb->Lock, oldIrql);
}

__forceinline ULONG CmvadrRingRead(_Inout_ CMVADR_RING_BUFFER* rb, _Out_writes_bytes_(maxBytes) UCHAR* out, _In_ ULONG maxBytes)
{
    if (!rb->Buffer || rb->SizeBytes == 0) return 0;

    // Enforce frame alignment.
    if (rb->BytesPerFrame != 0)
        maxBytes = (maxBytes / rb->BytesPerFrame) * rb->BytesPerFrame;
    if (maxBytes == 0)
        return 0;

    const ULONG bpf = rb->BytesPerFrame;
    if (bpf == 0)
        return 0;

    const ULONG framesMax = maxBytes / bpf;
    if (framesMax == 0)
        return 0;

    KIRQL oldIrql;
    KeAcquireSpinLock(&rb->Lock, &oldIrql);

    const ULONG framesToRead = (rb->FramesAvailable < framesMax) ? rb->FramesAvailable : framesMax;
    const ULONG bytesToRead = framesToRead * bpf;

    for (ULONG frame = 0; frame < framesToRead; frame++)
    {
        UCHAR* dst = out + (frame * bpf);
        const ULONG tail = rb->SizeBytes - rb->ReadPos;
        if (tail >= bpf)
        {
            RtlCopyMemory(dst, rb->Buffer + rb->ReadPos, bpf);
        }
        else
        {
            RtlCopyMemory(dst, rb->Buffer + rb->ReadPos, tail);
            RtlCopyMemory(dst + tail, rb->Buffer, bpf - tail);
        }

        rb->ReadPos = (rb->ReadPos + bpf) % rb->SizeBytes;
    }

    rb->FramesAvailable -= framesToRead;

    KeReleaseSpinLock(&rb->Lock, oldIrql);

    return bytesToRead;
}

typedef struct _CMVADR_ENDPOINT_STATE
{
    ULONG EndpointId;
    CMVADR_AUDIO_FORMAT Format;
    CMVADR_RING_BUFFER Ring;
} CMVADR_ENDPOINT_STATE;

// Global endpoint states (one per endpoint).
// In a real SysVAD fork you may prefer to hang this off your adapter object.
extern CMVADR_ENDPOINT_STATE g_CmvadrEndpoints[2];
