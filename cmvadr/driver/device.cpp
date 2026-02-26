#if !defined(CMVADR_PORTCLS)

#include "device.h"
#include "cmvadr_internal.h"

#include "ioctls.h"

#include <wdmsec.h>

// Security descriptor for the IOCTL control devices.
// We need to allow normal user-mode apps (router/probe) to open \\.\CMVADR_*.
// - SY/BA: full access
// - AU: read access (enough for FILE_READ_DATA gated IOCTLs)
static const WCHAR CMVADR_CONTROL_SDDL[] = L"D:P(A;;GA;;;SY)(A;;GA;;;BA)(A;;GR;;;AU)";

typedef struct _CMVADR_CONTROL_DEVICE_CONTEXT
{
    ULONG EndpointId;
} CMVADR_CONTROL_DEVICE_CONTEXT;

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(CMVADR_CONTROL_DEVICE_CONTEXT, CmvadrGetControlContext);

static WDFDEVICE g_GameControlDevice = WDF_NO_HANDLE;
static WDFDEVICE g_ShakerControlDevice = WDF_NO_HANDLE;

static NTSTATUS CreateOne(_In_ WDFDRIVER Driver, _In_ PCWSTR deviceName, _In_ PCWSTR dosName, _In_ ULONG endpointId, _Out_ WDFDEVICE* outDevice)
{
    UNICODE_STRING devName;
    UNICODE_STRING symLink;
    RtlInitUnicodeString(&devName, deviceName);
    RtlInitUnicodeString(&symLink, dosName);

    // Allocate a control-device init structure.
    PWDFDEVICE_INIT init = WdfControlDeviceInitAllocate(
        Driver,
        CMVADR_CONTROL_SDDL);

    if (init == NULL)
        return STATUS_INSUFFICIENT_RESOURCES;

    NTSTATUS status = WdfDeviceInitAssignName(init, &devName);
    if (!NT_SUCCESS(status))
    {
        WdfDeviceInitFree(init);
        return status;
    }

    WdfDeviceInitSetDeviceType(init, FILE_DEVICE_UNKNOWN);
    WdfDeviceInitSetExclusive(init, FALSE);
    WdfDeviceInitSetCharacteristics(init, FILE_DEVICE_SECURE_OPEN, FALSE);

    WDF_OBJECT_ATTRIBUTES attrs;
    WDF_OBJECT_ATTRIBUTES_INIT_CONTEXT_TYPE(&attrs, CMVADR_CONTROL_DEVICE_CONTEXT);

    WDFDEVICE device = WDF_NO_HANDLE;
    status = WdfDeviceCreate(&init, &attrs, &device);
    if (!NT_SUCCESS(status))
    {
        // init is freed by WdfDeviceCreate on success; on failure we still own it.
        WdfDeviceInitFree(init);
        return status;
    }

    auto ctx = CmvadrGetControlContext(device);
    ctx->EndpointId = endpointId;

    status = WdfDeviceCreateSymbolicLink(device, &symLink);
    if (!NT_SUCCESS(status))
    {
        WdfObjectDelete(device);
        return status;
    }

    // IOCTL queue
    WDF_IO_QUEUE_CONFIG qcfg;
    WDF_IO_QUEUE_CONFIG_INIT_DEFAULT_QUEUE(&qcfg, WdfIoQueueDispatchSequential);
    qcfg.EvtIoDeviceControl = CmvadrEvtIoDeviceControl;

    WDFQUEUE queue = WDF_NO_HANDLE;
    status = WdfIoQueueCreate(device, &qcfg, WDF_NO_OBJECT_ATTRIBUTES, &queue);
    if (!NT_SUCCESS(status))
    {
        WdfObjectDelete(device);
        return status;
    }

    WdfControlFinishInitializing(device);
    *outDevice = device;
    return STATUS_SUCCESS;
}

NTSTATUS CmvadrCreateControlDevices(_In_ WDFDRIVER Driver)
{
    // NOTE: These are KMDF control devices used only for IOCTL transport.
    // Your SysVAD/PortCls audio endpoints are separate.

    NTSTATUS status;

    status = CreateOne(Driver, L"\\Device\\CMVADR_Game", L"\\DosDevices\\CMVADR_Game", CMVADR_ENDPOINT_GAME, &g_GameControlDevice);
    if (!NT_SUCCESS(status))
        return status;

    status = CreateOne(Driver, L"\\Device\\CMVADR_Shaker", L"\\DosDevices\\CMVADR_Shaker", CMVADR_ENDPOINT_SHAKER, &g_ShakerControlDevice);
    if (!NT_SUCCESS(status))
    {
        CmvadrDeleteControlDevices();
        return status;
    }

    return STATUS_SUCCESS;
}

VOID CmvadrDeleteControlDevices()
{
    if (g_GameControlDevice != WDF_NO_HANDLE)
    {
        WdfObjectDelete(g_GameControlDevice);
        g_GameControlDevice = WDF_NO_HANDLE;
    }

    if (g_ShakerControlDevice != WDF_NO_HANDLE)
    {
        WdfObjectDelete(g_ShakerControlDevice);
        g_ShakerControlDevice = WDF_NO_HANDLE;
    }
}

ULONG CmvadrGetEndpointId(_In_ WDFDEVICE Device)
{
    auto ctx = CmvadrGetControlContext(Device);
    return ctx ? ctx->EndpointId : 0;
}

#endif // !defined(CMVADR_PORTCLS)
