# Copilot Instructions — Bass Shaker Driver (CMVADR)

This repo is the **kernel-mode foundation** of the stack (WDK / SysVAD / WaveRT scaffold). Builds are expected to happen in a Windows VM with Visual Studio + WDK.

## Stack context (multi-repo workspace)
- This driver is one part of a 3-repo “SimHub-style” stack (driver + router + Minecraft mod).
- Workspace-level overview + cross-repo contracts live in `../.github/copilot-instructions.md`.
- Router-side CMVADR ingest lives in `cm6206-app/cm6206_dual_router/CmvadrIoctlInput.cs`.

## Cross-repo contract (do not drift)
- Win32 paths: `\\.\CMVADR_Game` and `\\.\CMVADR_Shaker`
- IOCTL function numbers: `OPEN_STREAM = 0x801`, `READ = 0x802`, `GET_FORMAT = 0x803`
- Driver structs: `cmvadr/driver/ioctls.h` (contract header: `cmvadr/contract/cmvadr_ioctl_contract.h`)

If you change any of the above, you MUST update the router mirror in `cm6206-app/cm6206_dual_router/VirtualAudioDriverIoctl.cs`.

## Repo constraints
- Do not attempt to build here unless the user confirms WDK toolchain is installed.
- Prefer minimal, contract-preserving changes.
- Keep any SysVAD patch-point guidance in `cmvadr/docs/` up to date.
