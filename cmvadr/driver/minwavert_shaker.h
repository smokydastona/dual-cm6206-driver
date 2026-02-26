#pragma once

#include "common.h"
#include "cmvadr_internal.h"

// Placeholder for the Shaker WaveRT miniport (SysVAD fork).

class MiniWavertShaker
{
public:
    MiniWavertShaker();
    VOID OnRenderData(_In_reads_bytes_(byteCount) const UCHAR* data, _In_ ULONG byteCount);
};
