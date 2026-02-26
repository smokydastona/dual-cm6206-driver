#pragma once

// Device interface GUIDs (generate your own before shipping).
// These are optional for CMVADR because the router opens \\.\CMVADR_* by name,
// but they are useful if you later switch to interface enumeration.

#include <guiddef.h>

// {A1B2C3D4-1111-2222-3333-444455556666}
EXTERN_C const GUID GUID_DEVINTERFACE_CMVADR_GAME;

// {B2C3D4E5-7777-8888-9999-AAAABBBBCCCC}
EXTERN_C const GUID GUID_DEVINTERFACE_CMVADR_SHAKER;

// KSNAME strings
#define KSNAME_CMVADR_GAME   L"CMVADR_Game"
#define KSNAME_CMVADR_SHAKER L"CMVADR_Shaker"
