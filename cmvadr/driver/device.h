#pragma once

#include "common.h"

#if !defined(CMVADR_PORTCLS)

#include <wdf.h>

// Creates two control devices:
// - \\Device\\CMVADR_Game   with \\DosDevices\\CMVADR_Game
// - \\Device\\CMVADR_Shaker with \\DosDevices\\CMVADR_Shaker
//
// These are the objects user-mode opens via:
// - \\.\\CMVADR_Game
// - \\.\\CMVADR_Shaker

// KMDF control devices used for Win32 IOCTL endpoints:
// - \\.\CMVADR_Game
// - \\.\CMVADR_Shaker

NTSTATUS CmvadrCreateControlDevices(_In_ WDFDRIVER Driver);
VOID CmvadrDeleteControlDevices();

// Helper to identify which endpoint a control device represents.
ULONG CmvadrGetEndpointId(_In_ WDFDEVICE Device);

#endif // !defined(CMVADR_PORTCLS)
