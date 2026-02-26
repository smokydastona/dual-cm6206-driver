#pragma once

#include "common.h"
#include "cmvadr_internal.h"

// Initializes g_CmvadrEndpoints[] defaults and ring buffers.
VOID CmvadrInitEndpoints();

// Frees ring buffers.
VOID CmvadrCleanupEndpoints();

// Optional: update endpoint format negotiated by WaveRT and keep ring alignment.
VOID CmvadrSetEndpointFormat(_In_ ULONG endpointId, _In_ UINT32 sampleRate, _In_ UINT32 bitsPerSample, _In_ UINT32 channels);

// Called by the WaveRT render path (e.g. CMiniportWaveRTStream::WriteBytes) to ingest PCM.
VOID CmvadrIngestRenderBytes(_In_ ULONG endpointId, _In_reads_bytes_(byteCount) const UCHAR* data, _In_ ULONG byteCount);
