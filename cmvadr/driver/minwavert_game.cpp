#include "minwavert_game.h"

#include "endpoints.h"

MiniWavertGame::MiniWavertGame()
{
}

VOID MiniWavertGame::OnRenderData(_In_reads_bytes_(byteCount) const UCHAR* data, _In_ ULONG byteCount)
{
    CmvadrIngestRenderBytes(CMVADR_ENDPOINT_GAME, data, byteCount);
}
