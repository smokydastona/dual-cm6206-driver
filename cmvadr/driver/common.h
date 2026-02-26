#pragma once

// Common includes for WDM-style driver code.

#include <ntddk.h>
#include <wdm.h>
#include <ntstrsafe.h>

// Pool tag: 'CMVR'
#define CMVADR_POOL_TAG 'RVMC'

// Endpoint IDs (match user-mode assumptions/docs)
#define CMVADR_ENDPOINT_GAME   0
#define CMVADR_ENDPOINT_SHAKER 1
