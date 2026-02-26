#include "minwavert_shaker.h"

#include "endpoints.h"

MiniWavertShaker::MiniWavertShaker()
{
}

VOID MiniWavertShaker::OnRenderData(_In_reads_bytes_(byteCount) const UCHAR* data, _In_ ULONG byteCount)
{
    CmvadrIngestRenderBytes(CMVADR_ENDPOINT_SHAKER, data, byteCount);
}
