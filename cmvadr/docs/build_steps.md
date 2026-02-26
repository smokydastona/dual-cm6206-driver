# VM build steps (WDK)

This is the minimal checklist to go from this scaffold to installable artifacts.

## 1) VM prerequisites
- Windows 10/11 VM
- Visual Studio (with C++ + Driver Development components)
- WDK matching the VM OS/VS

## 2) Create the solution/project
This repo does not generate a working WDK project file automatically.

In Visual Studio (in the VM):
- Create/open a driver solution at `C:\dev\cmvadr\cmvadr.sln` (or wherever you cloned this folder)
- Add your SysVAD-based driver project
- Keep `driver\CMVADR.inf` as the package INF

## 3) Build
- Platform: `x64`
- Config: `Debug` or `Release`
- Build Solution

Outputs you should end up with:
- `CMVADR.sys`

## 4) Package + sign
- Generate catalog: `inf2cat /driver:driver /os:10_X64`
- Sign as appropriate (test signing for dev, attestation for distribution)

## 5) Install
- `pnputil /add-driver driver\CMVADR.inf /install`

## 6) Verify router handshake
Your router app (user-mode) expects to open:
- `\\.\\CMVADR_Game`
- `\\.\\CMVADR_Shaker`

So the driver must create DOS symlinks for those names.

Then run your probe command.
