# CMVADR (SysVAD/WaveRT fork) — VM-side driver workspace

This folder is intentionally a **WDK workspace scaffold** you will open in a Windows 10/11 VM with Visual Studio + WDK installed.

Repo-local layout (matches the checklist you posted):

```
cmvadr/
  cmvadr.sln               (placeholder — create in Visual Studio)
  driver/
    CMVADR.inf             (dual-endpoint INF template)
    ioctls.h
    ioctls.cpp
    (other .cpp/.h files will live here as you split the SysVAD fork)
  build/
    x64/
      Debug/
      Release/
```

## Locked user-mode contract (don’t change unless you also change the router)
The router opens:
- `\\.\\CMVADR_Game`
- `\\.\\CMVADR_Shaker`

And expects IOCTL function numbers:
- `OPEN_STREAM = 0x801`
- `READ       = 0x802`
- `GET_FORMAT = 0x803`

If your existing notes have READ/GET_FORMAT swapped, fix them here so it matches the router.

## Build (inside VM)
High level:
1) Install Visual Studio + WDK
2) Create/open a driver solution (KMDF/PortCls SysVAD-based)
3) Build x64 Debug/Release
4) Create CAT: `inf2cat`
5) Sign as needed (test/attestation)
6) Install: `pnputil /add-driver CMVADR.inf /install`

## Important note about `\\.\\CMVADR_*`
These Win32 IOCTL endpoints are implemented as **KMDF control devices**, separate from the PortCls/SysVAD audio endpoint filters.

An INF `AddInterface` entry does **not** automatically create `\\.\\Name` paths.

To make `CreateFile("\\\\.\\CMVADR_Game")` work, your driver must create a device object + DOS symbolic link:
- `\Device\CMVADR_Game` + `\DosDevices\CMVADR_Game`
- `\Device\CMVADR_Shaker` + `\DosDevices\CMVADR_Shaker`

(Alternative is interface-GUID enumeration from user mode, but that requires app changes.)

### Access / security
The control devices are created with an SDDL that allows **Authenticated Users** read access, so your router/probe should *not* need to run elevated to open `\\.\\CMVADR_Game` / `\\.\\CMVADR_Shaker`.

### IRQL-safety
The shared ring buffer uses a spin lock so it can safely be written from typical audio render paths that may run at elevated IRQL.
