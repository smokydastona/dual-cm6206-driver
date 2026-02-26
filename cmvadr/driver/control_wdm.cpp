#include "control_wdm.h"

#if defined(CMVADR_PORTCLS)

#include <wdmsec.h>

typedef struct _CMVADR_CONTROL_EXT
{
    ULONG EndpointId;
} CMVADR_CONTROL_EXT, *PCMVADR_CONTROL_EXT;

static PDEVICE_OBJECT g_CmvadrGameCtrl = nullptr;
static PDEVICE_OBJECT g_CmvadrShakerCtrl = nullptr;

// Security: allow Authenticated Users to open for read.
// SY/BA full, AU read.
static const WCHAR CMVADR_CONTROL_SDDL[] = L"D:P(A;;GA;;;SY)(A;;GA;;;BA)(A;;GR;;;AU)";

static NTSTATUS CreateOne(
    _In_ PDRIVER_OBJECT DriverObject,
    _In_ PCWSTR deviceName,
    _In_ PCWSTR dosName,
    _In_ ULONG endpointId,
    _Out_ PDEVICE_OBJECT* outDevice)
{
    UNICODE_STRING devName;
    UNICODE_STRING symLink;
    RtlInitUnicodeString(&devName, deviceName);
    RtlInitUnicodeString(&symLink, dosName);

    PDEVICE_OBJECT deviceObject = nullptr;

    NTSTATUS status = IoCreateDeviceSecure(
        DriverObject,
        sizeof(CMVADR_CONTROL_EXT),
        &devName,
        FILE_DEVICE_UNKNOWN,
        FILE_DEVICE_SECURE_OPEN,
        FALSE,
        &CMVADR_CONTROL_SDDL[0],
        nullptr,
        &deviceObject);

    if (!NT_SUCCESS(status))
        return status;

    auto ext = reinterpret_cast<PCMVADR_CONTROL_EXT>(deviceObject->DeviceExtension);
    ext->EndpointId = endpointId;

    status = IoCreateSymbolicLink(&symLink, &devName);
    if (!NT_SUCCESS(status))
    {
        IoDeleteDevice(deviceObject);
        return status;
    }

    deviceObject->Flags &= ~DO_DEVICE_INITIALIZING;
    *outDevice = deviceObject;
    return STATUS_SUCCESS;
}

NTSTATUS CmvadrCreateControlDevicesWdm(_In_ PDRIVER_OBJECT DriverObject)
{
    NTSTATUS status = CreateOne(DriverObject,
        L"\\Device\\CMVADR_Game",
        L"\\DosDevices\\CMVADR_Game",
        CMVADR_ENDPOINT_GAME,
        &g_CmvadrGameCtrl);

    if (!NT_SUCCESS(status))
        return status;

    status = CreateOne(DriverObject,
        L"\\Device\\CMVADR_Shaker",
        L"\\DosDevices\\CMVADR_Shaker",
        CMVADR_ENDPOINT_SHAKER,
        &g_CmvadrShakerCtrl);

    if (!NT_SUCCESS(status))
    {
        CmvadrDeleteControlDevicesWdm();
        return status;
    }

    return STATUS_SUCCESS;
}

VOID CmvadrDeleteControlDevicesWdm()
{
    if (g_CmvadrGameCtrl)
    {
        UNICODE_STRING symLink;
        RtlInitUnicodeString(&symLink, L"\\DosDevices\\CMVADR_Game");
        IoDeleteSymbolicLink(&symLink);

        IoDeleteDevice(g_CmvadrGameCtrl);
        g_CmvadrGameCtrl = nullptr;
    }

    if (g_CmvadrShakerCtrl)
    {
        UNICODE_STRING symLink;
        RtlInitUnicodeString(&symLink, L"\\DosDevices\\CMVADR_Shaker");
        IoDeleteSymbolicLink(&symLink);

        IoDeleteDevice(g_CmvadrShakerCtrl);
        g_CmvadrShakerCtrl = nullptr;
    }
}

ULONG CmvadrGetEndpointIdFromControlDevice(_In_ PDEVICE_OBJECT DeviceObject)
{
    if (!DeviceObject || !DeviceObject->DeviceExtension)
        return 0;

    auto ext = reinterpret_cast<PCMVADR_CONTROL_EXT>(DeviceObject->DeviceExtension);
    return ext->EndpointId;
}

BOOLEAN CmvadrIsControlDevice(_In_ PDEVICE_OBJECT DeviceObject)
{
    return (DeviceObject == g_CmvadrGameCtrl) || (DeviceObject == g_CmvadrShakerCtrl);
}

#endif // defined(CMVADR_PORTCLS)
