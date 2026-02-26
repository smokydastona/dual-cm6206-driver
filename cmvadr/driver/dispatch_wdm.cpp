#include "dispatch_wdm.h"

#if defined(CMVADR_PORTCLS)

#include "ioctls.h"
#include "endpoints.h"
#include "control_wdm.h"

static __forceinline VOID Complete(_Inout_ PIRP Irp, _In_ NTSTATUS status, _In_ ULONG_PTR info)
{
    Irp->IoStatus.Status = status;
    Irp->IoStatus.Information = info;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
}

_Use_decl_annotations_
extern "C" NTSTATUS CmvadrCreate(PDEVICE_OBJECT DeviceObject, PIRP Irp)
{
    UNREFERENCED_PARAMETER(DeviceObject);
    Complete(Irp, STATUS_SUCCESS, 0);
    return STATUS_SUCCESS;
}

_Use_decl_annotations_
extern "C" NTSTATUS CmvadrClose(PDEVICE_OBJECT DeviceObject, PIRP Irp)
{
    UNREFERENCED_PARAMETER(DeviceObject);
    Complete(Irp, STATUS_SUCCESS, 0);
    return STATUS_SUCCESS;
}

static NTSTATUS HandleOpenStream(_Inout_ PIRP Irp)
{
    Complete(Irp, STATUS_SUCCESS, 0);
    return STATUS_SUCCESS;
}

static NTSTATUS HandleGetFormat(_In_ ULONG endpointId, _Inout_ PIRP Irp, _In_ ULONG outLen)
{
    if (outLen < sizeof(CMVADR_AUDIO_FORMAT))
    {
        Complete(Irp, STATUS_BUFFER_TOO_SMALL, 0);
        return STATUS_BUFFER_TOO_SMALL;
    }

    auto outFmt = reinterpret_cast<CMVADR_AUDIO_FORMAT*>(Irp->AssociatedIrp.SystemBuffer);
    if (!outFmt)
    {
        Complete(Irp, STATUS_INVALID_PARAMETER, 0);
        return STATUS_INVALID_PARAMETER;
    }

    *outFmt = g_CmvadrEndpoints[endpointId].Format;
    Complete(Irp, STATUS_SUCCESS, sizeof(CMVADR_AUDIO_FORMAT));
    return STATUS_SUCCESS;
}

static NTSTATUS HandleRead(_In_ ULONG endpointId, _Inout_ PIRP Irp, _In_ ULONG inLen, _In_ ULONG outLen)
{
    if (inLen < sizeof(CMVADR_READ_REQUEST) || outLen < sizeof(UINT32))
    {
        Complete(Irp, STATUS_INVALID_PARAMETER, 0);
        return STATUS_INVALID_PARAMETER;
    }

    auto req = reinterpret_cast<const CMVADR_READ_REQUEST*>(Irp->AssociatedIrp.SystemBuffer);
    if (!req)
    {
        Complete(Irp, STATUS_INVALID_PARAMETER, 0);
        return STATUS_INVALID_PARAMETER;
    }

    // METHOD_OUT_DIRECT output: payload buffer is described by Irp->MdlAddress
    // SystemBuffer is still used for the METHOD_BUFFERED input.
    UCHAR* outBase = reinterpret_cast<UCHAR*>(MmGetSystemAddressForMdlSafe(Irp->MdlAddress, NormalPagePriority | MdlMappingNoExecute));
    if (!outBase)
    {
        Complete(Irp, STATUS_INSUFFICIENT_RESOURCES, 0);
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    auto outResp = reinterpret_cast<CMVADR_READ_RESPONSE*>(outBase);

    const ULONG bytesPerSample = (g_CmvadrEndpoints[endpointId].Format.BitsPerSample + 7u) / 8u;
    const ULONG bytesPerFrame = g_CmvadrEndpoints[endpointId].Format.Channels * bytesPerSample;
    if (bytesPerFrame == 0)
    {
        outResp->FramesReturned = 0;
        Complete(Irp, STATUS_SUCCESS, sizeof(UINT32));
        return STATUS_SUCCESS;
    }

    ULONG maxPayload = (outLen > sizeof(UINT32)) ? (outLen - sizeof(UINT32)) : 0;
    maxPayload = (maxPayload / bytesPerFrame) * bytesPerFrame;

    const ULONGLONG requestedBytes64 = (ULONGLONG)req->RequestedFrames * (ULONGLONG)bytesPerFrame;
    ULONG requestedBytes = (requestedBytes64 > (ULONGLONG)maxPayload) ? maxPayload : (ULONG)requestedBytes64;

    const ULONG bytesRead = CmvadrRingRead(&g_CmvadrEndpoints[endpointId].Ring, outResp->Data, requestedBytes);
    outResp->FramesReturned = bytesRead / bytesPerFrame;

    Complete(Irp, STATUS_SUCCESS, sizeof(UINT32) + bytesRead);
    return STATUS_SUCCESS;
}

_Use_decl_annotations_
extern "C" NTSTATUS CmvadrDeviceControl(PDEVICE_OBJECT DeviceObject, PIRP Irp)
{
    auto stack = IoGetCurrentIrpStackLocation(Irp);
    const ULONG code = stack->Parameters.DeviceIoControl.IoControlCode;

    const ULONG inLen = stack->Parameters.DeviceIoControl.InputBufferLength;
    const ULONG outLen = stack->Parameters.DeviceIoControl.OutputBufferLength;

    if (!CmvadrIsControlDevice(DeviceObject))
    {
        Complete(Irp, STATUS_INVALID_DEVICE_REQUEST, 0);
        return STATUS_INVALID_DEVICE_REQUEST;
    }

    const ULONG endpointId = CmvadrGetEndpointIdFromControlDevice(DeviceObject);
    if (endpointId > 1)
    {
        Complete(Irp, STATUS_INVALID_DEVICE_REQUEST, 0);
        return STATUS_INVALID_DEVICE_REQUEST;
    }

    switch (code)
    {
        case IOCTL_CMVADR_OPEN_STREAM:
            return HandleOpenStream(Irp);

        case IOCTL_CMVADR_GET_FORMAT:
            return HandleGetFormat(endpointId, Irp, outLen);

        case IOCTL_CMVADR_READ:
            return HandleRead(endpointId, Irp, inLen, outLen);

        default:
            Complete(Irp, STATUS_INVALID_DEVICE_REQUEST, 0);
            return STATUS_INVALID_DEVICE_REQUEST;
    }
}

#endif // defined(CMVADR_PORTCLS)
