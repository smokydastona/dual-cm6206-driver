#if !defined(CMVADR_PORTCLS)

#include "ioctls.h"

#include "device.h"
#include "cmvadr_internal.h"

static VOID HandleOpenStream(_In_ WDFREQUEST Request)
{
    WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
}

static VOID HandleGetFormat(_In_ WDFDEVICE Device, _In_ WDFREQUEST Request, _In_ size_t OutputBufferLength)
{
    if (OutputBufferLength < sizeof(CMVADR_AUDIO_FORMAT))
    {
        WdfRequestCompleteWithInformation(Request, STATUS_BUFFER_TOO_SMALL, 0);
        return;
    }

    const ULONG endpointId = CmvadrGetEndpointId(Device);
    if (endpointId > 1)
    {
        WdfRequestCompleteWithInformation(Request, STATUS_INVALID_PARAMETER, 0);
        return;
    }

    CMVADR_AUDIO_FORMAT* outFmt = nullptr;
    size_t outSize = 0;
    NTSTATUS status = WdfRequestRetrieveOutputBuffer(Request, sizeof(CMVADR_AUDIO_FORMAT), (PVOID*)&outFmt, &outSize);
    if (!NT_SUCCESS(status) || outFmt == nullptr)
    {
        WdfRequestCompleteWithInformation(Request, status, 0);
        return;
    }

    *outFmt = g_CmvadrEndpoints[endpointId].Format;
    WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, sizeof(CMVADR_AUDIO_FORMAT));
}

static VOID HandleRead(_In_ WDFDEVICE Device, _In_ WDFREQUEST Request, _In_ size_t InputBufferLength, _In_ size_t OutputBufferLength)
{
    if (InputBufferLength < sizeof(CMVADR_READ_REQUEST) || OutputBufferLength < sizeof(UINT32))
    {
        WdfRequestCompleteWithInformation(Request, STATUS_INVALID_PARAMETER, 0);
        return;
    }

    const ULONG endpointId = CmvadrGetEndpointId(Device);
    if (endpointId > 1)
    {
        WdfRequestCompleteWithInformation(Request, STATUS_INVALID_PARAMETER, 0);
        return;
    }

    const CMVADR_READ_REQUEST* req = nullptr;
    size_t inSize = 0;
    NTSTATUS status = WdfRequestRetrieveInputBuffer(Request, sizeof(CMVADR_READ_REQUEST), (PVOID*)&req, &inSize);
    if (!NT_SUCCESS(status) || req == nullptr)
    {
        WdfRequestCompleteWithInformation(Request, status, 0);
        return;
    }

    UCHAR* outBase = nullptr;
    size_t outSize = 0;
    status = WdfRequestRetrieveOutputBuffer(Request, sizeof(UINT32), (PVOID*)&outBase, &outSize);
    if (!NT_SUCCESS(status) || outBase == nullptr)
    {
        WdfRequestCompleteWithInformation(Request, status, 0);
        return;
    }

    // Layout: UINT32 FramesReturned + PCM payload
    auto outResp = reinterpret_cast<CMVADR_READ_RESPONSE*>(outBase);

    const ULONG bytesPerSample = (g_CmvadrEndpoints[endpointId].Format.BitsPerSample + 7u) / 8u;
    const ULONG bytesPerFrame = g_CmvadrEndpoints[endpointId].Format.Channels * bytesPerSample;
    if (bytesPerFrame == 0)
    {
        outResp->FramesReturned = 0;
        WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, sizeof(UINT32));
        return;
    }

    ULONG maxPayload = (ULONG)((outSize > sizeof(UINT32)) ? (outSize - sizeof(UINT32)) : 0);
    maxPayload = (maxPayload / bytesPerFrame) * bytesPerFrame;

    const ULONGLONG requestedBytes64 = (ULONGLONG)req->RequestedFrames * (ULONGLONG)bytesPerFrame;
    ULONG requestedBytes = (requestedBytes64 > (ULONGLONG)maxPayload) ? maxPayload : (ULONG)requestedBytes64;

    const ULONG bytesRead = CmvadrRingRead(&g_CmvadrEndpoints[endpointId].Ring, outResp->Data, requestedBytes);
    outResp->FramesReturned = bytesRead / bytesPerFrame;

    WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, sizeof(UINT32) + bytesRead);
}

VOID CmvadrEvtIoDeviceControl(
    _In_ WDFQUEUE Queue,
    _In_ WDFREQUEST Request,
    _In_ size_t OutputBufferLength,
    _In_ size_t InputBufferLength,
    _In_ ULONG IoControlCode)
{
    WDFDEVICE device = WdfIoQueueGetDevice(Queue);

    switch (IoControlCode)
    {
        case IOCTL_CMVADR_OPEN_STREAM:
            HandleOpenStream(Request);
            return;

        case IOCTL_CMVADR_GET_FORMAT:
            HandleGetFormat(device, Request, OutputBufferLength);
            return;

        case IOCTL_CMVADR_READ:
            HandleRead(device, Request, InputBufferLength, OutputBufferLength);
            return;

        default:
            WdfRequestCompleteWithInformation(Request, STATUS_INVALID_DEVICE_REQUEST, 0);
            return;
    }
}

#endif // !defined(CMVADR_PORTCLS)
