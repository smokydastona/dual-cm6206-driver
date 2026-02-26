#pragma once

#include "common.h"

#if defined(CMVADR_PORTCLS)

// Creates two named control devices for the user-mode router:
// - \\.\CMVADR_Game
// - \\.\CMVADR_Shaker
//
// These are *not* the PortCls audio endpoints; they are sideband IOCTL devices.
NTSTATUS CmvadrCreateControlDevicesWdm(_In_ PDRIVER_OBJECT DriverObject);
VOID CmvadrDeleteControlDevicesWdm();

// Returns endpoint id (0=Game, 1=Shaker) for a control device object.
ULONG CmvadrGetEndpointIdFromControlDevice(_In_ PDEVICE_OBJECT DeviceObject);

// Returns TRUE iff DeviceObject is one of the CMVADR named IOCTL control devices.
BOOLEAN CmvadrIsControlDevice(_In_ PDEVICE_OBJECT DeviceObject);

#endif // defined(CMVADR_PORTCLS)
