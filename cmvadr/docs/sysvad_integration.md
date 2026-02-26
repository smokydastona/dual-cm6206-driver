# SysVAD → CMVADR integration (repo-specific checklist)

This repo already contains the **user-mode IOCTL contract** and a **kernel ring buffer**. What’s still missing is the **actual SysVAD/PortCls WaveRT endpoint implementation** that produces the PCM which gets written into the ring.

## What’s already implemented in this repo

### 1) User-mode IOCTL transport (KMDF control devices)
- Two control devices are created at driver init:
  - `\\.\CMVADR_Game`
  - `\\.\CMVADR_Shaker`
- IOCTLs and function numbers are locked in:
  - `IOCTL_CMVADR_OPEN_STREAM` (0x801)
  - `IOCTL_CMVADR_READ`        (0x802)
  - `IOCTL_CMVADR_GET_FORMAT`  (0x803)

See:
- `driver/ioctls.h`
- `driver/ioctls.cpp`
- `driver/device.cpp`
- `driver/driver.cpp`

PortCls/WDM variant (for SysVAD forks):
- `driver/control_wdm.cpp` (creates `\\.\CMVADR_*` without KMDF)
- `driver/dispatch_wdm.cpp` (IRP_MJ_DEVICE_CONTROL implements the same IOCTL contract)

### 2) Ring buffer (kernel-safe, IRQL-safe locking)
The ring buffer lives in `driver/cmvadr_internal.h` and is shared between:
- the WaveRT render miniport write path (kernel producer)
- the IOCTL read path (user-mode consumer)

## What’s intentionally still TODO (WDK / SysVAD fork work)

### A) Turn this into a real SysVAD-based audio driver
Right now, the repo’s `DriverEntry` in `driver/driver.cpp` is a **non-PnP KMDF driver** that exists to host the IOCTL control devices.

This repo also contains a **PortCls/WDM skeleton** (meant for a SysVAD fork) that is enabled by compiling with:
- `CMVADR_PORTCLS` defined

To expose **actual Windows playback endpoints** (“Virtual Game Audio”, “Virtual Shaker Audio”), you must:
- fork SysVAD (or similar PortCls sample)
- implement a PnP audio driver (PortCls + WaveRT)
- make the WaveRT render path call `CmvadrRingWrite(...)`

Practical approach:
- Keep the IOCTL control-device code as-is.
- Integrate it into the SysVAD driver binary, and call `CmvadrCreateControlDevices(WdfDriver)` during driver init.

PortCls/WDM approach (SysVAD forks):
- Use `driver/control_wdm.cpp` + `driver/dispatch_wdm.cpp` instead of the KMDF control device.
- `DriverEntry` in `driver/driver.cpp` switches to `PcInitializeAdapterDriver(...)` when `CMVADR_PORTCLS` is defined.

### B) Implement two endpoint filters
Files are placeholders today:
- `driver/wavertfilter_game.cpp`
- `driver/wavertfilter_shaker.cpp`

These should end up defining **two KS filter descriptors**, each pointing at its own pin factory list (Game vs Shaker), so Windows sees two separate playback devices.

### C) Implement topology
- `driver/mintopo.cpp` is a placeholder.

In SysVAD, topology + wave filters are typically paired per endpoint (render path). You’ll need to duplicate the relevant topology for each endpoint or parameterize it.

### D) Wire the WaveRT render path to the ring buffer
Minimal intent is already expressed in:
- `driver/minwavert_game.cpp` → `CmvadrRingWrite(&g_CmvadrEndpoints[GAME].Ring, ...)`
- `driver/minwavert_shaker.cpp` → `CmvadrRingWrite(&g_CmvadrEndpoints[SHAKER].Ring, ...)`

In the real SysVAD fork, call these from the point where audio engine-produced PCM frames are available (render stream processing).

If you’re integrating into SysVAD’s `CMiniportWaveRTStream::WriteBytes`, the intended call is:
- `CmvadrIngestRenderBytes(CMVADR_ENDPOINT_GAME, Buffer, ByteCount)`
or
- `CmvadrIngestRenderBytes(CMVADR_ENDPOINT_SHAKER, Buffer, ByteCount)`

See `driver/endpoints.h`.

## INF notes (dual endpoints)
The current INF (`driver/CMVADR.inf`) is a template.

Two common patterns:
1) **Two root-enumerated device instances** (recommended for “two playback devices”):
   - `ROOT\CMVADR_GAME`
   - `ROOT\CMVADR_SHAKER`
   Each instance creates one endpoint.

2) **One device instance that registers two endpoints** (more complex):
   - one PnP devnode
   - driver registers two audio filters

Important: if your `StartDevice` registers **both** `WaveRT_Game` and `WaveRT_Shaker` (see `driver/portcls_adapter.cpp`), do **not** install two separate devnodes *unless* you gate registration per instance.

Whichever you choose, keep in mind:
- INF cannot create `\\.\CMVADR_*` names; those are created by `driver/device.cpp` via `\Device\...` + `\DosDevices\...`.
- If you choose pattern (1), you’ll want a per-instance registry value (e.g. EndpointId = 0/1) so your driver knows which endpoint to expose for that devnode.

## IOCTL routing (important)
Avoid routing IOCTLs based on `FileObject->FileName` string comparisons (it’s often empty or not what you expect for `\\.\Name` opens).

Preferred patterns:
- KMDF control devices: store endpoint id in the WDF device context (this repo already does that).
- WDM control devices: store endpoint id in `DeviceObject->DeviceExtension` (this repo does that in `driver/control_wdm.cpp`).

## Classic SysVAD (Option A) — exact patch points

For the classic SysVAD lineage, the render write path is still:
- `CMiniportWaveRTStream::WriteBytes(...)`

The only two decisions you must make are:
1) how the stream determines whether it belongs to **Game** or **Shaker**
2) where to call the ingest helper

### 1) Propagate endpoint id into the miniport instance

In your SysVAD fork, add a small field to your WaveRT miniport object (or a shared base class) that identifies the endpoint:

```cpp
// In your WaveRT miniport class (or base):
ULONG m_CmvadrEndpointId; // 0=Game, 1=Shaker
```

Then, in the two factory functions (the ones you already have):
- `CreateMiniportWaveRT_Game(...)` sets `m_CmvadrEndpointId = CMVADR_ENDPOINT_GAME`
- `CreateMiniportWaveRT_Shaker(...)` sets `m_CmvadrEndpointId = CMVADR_ENDPOINT_SHAKER`

This is the cleanest way to make `WriteBytes()` choose GAME vs SHAKER without relying on filenames, GUID lookups, or global pointers.

### 2) One-liner patch in WriteBytes

In the file that defines `CMiniportWaveRTStream::WriteBytes(...)` (classic SysVAD often calls it `minwavertstream.cpp`), add:

```cpp
#include "endpoints.h"  // from this repo’s cmvadr/driver/
```

Then inside `WriteBytes(...)`, after you’ve confirmed `m_pMiniport` is valid (and before returning success), add exactly:

```cpp
auto* mp = reinterpret_cast<CMiniportWaveRT_Base*>(m_pMiniport);
CmvadrIngestRenderBytes(mp->m_CmvadrEndpointId, Buffer, ByteCount);
```

That’s the entire WaveRT → ring-buffer integration.

### (Optional but recommended) Keep GET_FORMAT truthful

Your user-mode router calls `IOCTL_CMVADR_GET_FORMAT` and expects an accurate format.

Classic SysVAD negotiates format during stream initialization / format set. At the point where SysVAD commits the final `WAVEFORMATEX/WAVEFORMATEXTENSIBLE` for the render stream, call:

```cpp
CmvadrSetEndpointFormat(mp->m_CmvadrEndpointId, sampleRate, bitsPerSample, channels);
```

So the IOCTL read side and the renderer stay consistent.

## Build output expectations (in your WDK VM)
After the SysVAD fork work is done, the artifacts you drop back into this repo are:
- `CMVADR.sys`
- `CMVADR.inf`
- `CMVADR.cat`

(Where they live depends on your installer’s expectations; this repo’s scaffold assumes `cmvadr/build/x64/{Debug|Release}` for binaries and `cmvadr/driver` for the INF.)
