#include "endpoints.h"

// Global endpoint state storage (two endpoints)
CMVADR_ENDPOINT_STATE g_CmvadrEndpoints[2] = { 0 };

static VOID InitOne(_In_ ULONG endpointId, _In_ UINT32 sampleRate, _In_ UINT32 bitsPerSample, _In_ UINT32 channels)
{
    g_CmvadrEndpoints[endpointId].EndpointId = endpointId;
    g_CmvadrEndpoints[endpointId].Format.SampleRate = sampleRate;
    g_CmvadrEndpoints[endpointId].Format.BitsPerSample = bitsPerSample;
    g_CmvadrEndpoints[endpointId].Format.Channels = channels;

    const ULONG bytesPerSample = (bitsPerSample + 7u) / 8u;
    ULONG bytesPerFrame = channels * bytesPerSample;
    if (bytesPerFrame == 0)
        bytesPerFrame = 4;

    // Default: 1 second of audio.
    ULONG sizeBytes = sampleRate * bytesPerFrame;
    CmvadrRingInit(&g_CmvadrEndpoints[endpointId].Ring, sizeBytes, bytesPerFrame);
}

VOID CmvadrInitEndpoints()
{
    // Defaults used until the WaveRT miniports negotiate a real format.
    // If you want strict stereo int16, update these via CmvadrSetEndpointFormat.
    InitOne(CMVADR_ENDPOINT_GAME, 48000, 32, 8);
    InitOne(CMVADR_ENDPOINT_SHAKER, 48000, 32, 8);
}

VOID CmvadrCleanupEndpoints()
{
    for (int i = 0; i < 2; i++)
        CmvadrRingFree(&g_CmvadrEndpoints[i].Ring);
}

VOID CmvadrSetEndpointFormat(_In_ ULONG endpointId, _In_ UINT32 sampleRate, _In_ UINT32 bitsPerSample, _In_ UINT32 channels)
{
    if (endpointId > 1)
        return;

    // Reinitialize ring buffer so BytesPerFrame alignment stays correct.
    CmvadrRingFree(&g_CmvadrEndpoints[endpointId].Ring);
    InitOne(endpointId, sampleRate, bitsPerSample, channels);
}

VOID CmvadrIngestRenderBytes(_In_ ULONG endpointId, _In_reads_bytes_(byteCount) const UCHAR* data, _In_ ULONG byteCount)
{
    if (endpointId > 1)
        return;

    // Ring helpers already enforce frame alignment; any trailing partial frame is dropped.
    CmvadrRingWrite(&g_CmvadrEndpoints[endpointId].Ring, data, byteCount);
}
