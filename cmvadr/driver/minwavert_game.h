#pragma once

#include "common.h"
#include "cmvadr_internal.h"

// Placeholder for the Game WaveRT miniport (SysVAD fork).
// In the real implementation, your render path should call CmvadrRingWrite()
// with PCM frames written by the audio engine.

class MiniWavertGame
{
public:
    MiniWavertGame();

    // Called from your render stream path when PCM is produced.
    VOID OnRenderData(_In_reads_bytes_(byteCount) const UCHAR* data, _In_ ULONG byteCount);
};
