#pragma once

#include "common.h"

#if defined(CMVADR_PORTCLS)

extern "C" NTSTATUS CmvadrAddDevice(_In_ PDRIVER_OBJECT DriverObject, _In_ PDEVICE_OBJECT PhysicalDeviceObject);
extern "C" NTSTATUS CmvadrStartDevice(_In_ PDEVICE_OBJECT DeviceObject, _In_ PIRP Irp, _In_ PRESOURCELIST ResourceList);

// Frees any UNICODE_STRING allocations performed during IoRegisterDeviceInterface.
VOID CmvadrPortclsCleanupInterfaces();

#endif // defined(CMVADR_PORTCLS)
