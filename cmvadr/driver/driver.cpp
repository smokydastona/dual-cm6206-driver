#include "driver.h"

#include "endpoints.h"

#if defined(CMVADR_PORTCLS)

#include <portcls.h>

#include "portcls_adapter.h"
#include "dispatch_wdm.h"
#include "control_wdm.h"

static VOID CmvadrUnload(_In_ PDRIVER_OBJECT DriverObject)
{
    UNREFERENCED_PARAMETER(DriverObject);

    CmvadrPortclsCleanupInterfaces();
    CmvadrDeleteControlDevicesWdm();
    CmvadrCleanupEndpoints();
}

extern "C" NTSTATUS DriverEntry(_In_ PDRIVER_OBJECT DriverObject, _In_ PUNICODE_STRING RegistryPath)
{
    CmvadrInitEndpoints();

    NTSTATUS status = PcInitializeAdapterDriver(
        DriverObject,
        RegistryPath,
        CmvadrAddDevice);

    if (!NT_SUCCESS(status))
    {
        CmvadrCleanupEndpoints();
        return status;
    }

    // Sideband IOCTL transport.
    DriverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = CmvadrDeviceControl;
    DriverObject->MajorFunction[IRP_MJ_CREATE] = CmvadrCreate;
    DriverObject->MajorFunction[IRP_MJ_CLOSE] = CmvadrClose;
    DriverObject->DriverUnload = CmvadrUnload;

    status = CmvadrCreateControlDevicesWdm(DriverObject);
    if (!NT_SUCCESS(status))
    {
        CmvadrUnload(DriverObject);
        return status;
    }

    return STATUS_SUCCESS;
}

#else

#include "device.h"

#include "cmvadr_internal.h"

VOID CmvadrEvtDriverContextCleanup(_In_ WDFOBJECT /*DriverObject*/)
{
    CmvadrDeleteControlDevices();
    CmvadrCleanupEndpoints();
}

extern "C" NTSTATUS DriverEntry(_In_ PDRIVER_OBJECT DriverObject, _In_ PUNICODE_STRING RegistryPath)
{
    WDF_DRIVER_CONFIG config;
    WDF_DRIVER_CONFIG_INIT(&config, WDF_NO_EVENT_CALLBACK);
    config.DriverInitFlags |= WdfDriverInitNonPnpDriver;

    WDF_OBJECT_ATTRIBUTES attrs;
    WDF_OBJECT_ATTRIBUTES_INIT(&attrs);
    attrs.EvtCleanupCallback = CmvadrEvtDriverContextCleanup;

    WDFDRIVER driver = WDF_NO_HANDLE;
    NTSTATUS status = WdfDriverCreate(DriverObject, RegistryPath, &attrs, &config, &driver);
    if (!NT_SUCCESS(status))
        return status;

    CmvadrInitEndpoints();

    // Create the IOCTL control devices (\\.\CMVADR_Game / \\.\CMVADR_Shaker)
    return CmvadrCreateControlDevices(driver);
}

#endif
