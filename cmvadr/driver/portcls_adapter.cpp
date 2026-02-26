#include "portcls_adapter.h"

#if defined(CMVADR_PORTCLS)

#include <portcls.h>

#include "cmvadr_guids.h"

static UNICODE_STRING g_GameInterfaceName = { 0 };
static UNICODE_STRING g_ShakerInterfaceName = { 0 };
static BOOLEAN g_InterfacesEnabled = FALSE;

// These factory functions are provided by your SysVAD fork.
extern "C" NTSTATUS CreateMiniportTopology(_Out_ PUNKNOWN* Unknown, _In_ REFCLSID, _In_ PUNKNOWN UnknownOuter, _In_ POOL_TYPE PoolType);
extern "C" NTSTATUS CreateMiniportWaveRT_Game(_Out_ PUNKNOWN* Unknown, _In_ REFCLSID, _In_ PUNKNOWN UnknownOuter, _In_ POOL_TYPE PoolType);
extern "C" NTSTATUS CreateMiniportWaveRT_Shaker(_Out_ PUNKNOWN* Unknown, _In_ REFCLSID, _In_ PUNKNOWN UnknownOuter, _In_ POOL_TYPE PoolType);

_Use_decl_annotations_
extern "C" NTSTATUS CmvadrAddDevice(PDRIVER_OBJECT DriverObject, PDEVICE_OBJECT PhysicalDeviceObject)
{
    return PcAddAdapterDevice(
        DriverObject,
        PhysicalDeviceObject,
        CmvadrStartDevice,
        MAX_MINIPORTS,
        0);
}

_Use_decl_annotations_
extern "C" NTSTATUS CmvadrStartDevice(PDEVICE_OBJECT DeviceObject, PIRP Irp, PRESOURCELIST ResourceList)
{
    UNREFERENCED_PARAMETER(Irp);
    UNREFERENCED_PARAMETER(ResourceList);

    NTSTATUS status;

    // Topology miniport (shared)
    status = PcRegisterSubdevice(
        DeviceObject,
        L"Topology",
        CreateMiniportTopology,
        CreateMiniportTopology,
        nullptr,
        nullptr,
        0,
        nullptr);
    if (!NT_SUCCESS(status)) return status;

    // WaveRT Game
    status = PcRegisterSubdevice(
        DeviceObject,
        L"WaveRT_Game",
        CreateMiniportWaveRT_Game,
        CreateMiniportWaveRT_Game,
        nullptr,
        nullptr,
        0,
        nullptr);
    if (!NT_SUCCESS(status)) return status;

    // WaveRT Shaker
    status = PcRegisterSubdevice(
        DeviceObject,
        L"WaveRT_Shaker",
        CreateMiniportWaveRT_Shaker,
        CreateMiniportWaveRT_Shaker,
        nullptr,
        nullptr,
        0,
        nullptr);
    if (!NT_SUCCESS(status)) return status;

    // Optional: publish device interfaces (useful for enumeration-based user-mode apps).
    // Your router currently uses \\.\CMVADR_* names, so this is not required for the IOCTL path.
    if (!g_InterfacesEnabled)
    {
        status = IoRegisterDeviceInterface(DeviceObject, &GUID_DEVINTERFACE_CMVADR_GAME, nullptr, &g_GameInterfaceName);
        if (!NT_SUCCESS(status)) return status;

        status = IoRegisterDeviceInterface(DeviceObject, &GUID_DEVINTERFACE_CMVADR_SHAKER, nullptr, &g_ShakerInterfaceName);
        if (!NT_SUCCESS(status)) return status;

        status = IoSetDeviceInterfaceState(&g_GameInterfaceName, TRUE);
        if (!NT_SUCCESS(status)) return status;

        status = IoSetDeviceInterfaceState(&g_ShakerInterfaceName, TRUE);
        if (!NT_SUCCESS(status)) return status;

        g_InterfacesEnabled = TRUE;
    }

    return STATUS_SUCCESS;
}

VOID CmvadrPortclsCleanupInterfaces()
{
    if (g_InterfacesEnabled)
    {
        (VOID)IoSetDeviceInterfaceState(&g_GameInterfaceName, FALSE);
        (VOID)IoSetDeviceInterfaceState(&g_ShakerInterfaceName, FALSE);
        g_InterfacesEnabled = FALSE;
    }

    if (g_GameInterfaceName.Buffer)
        RtlFreeUnicodeString(&g_GameInterfaceName);
    if (g_ShakerInterfaceName.Buffer)
        RtlFreeUnicodeString(&g_ShakerInterfaceName);
}

#endif // defined(CMVADR_PORTCLS)
