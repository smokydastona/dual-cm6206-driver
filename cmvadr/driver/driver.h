#pragma once

#include "common.h"

#include <wdf.h>

extern "C" DRIVER_INITIALIZE DriverEntry;

EVT_WDF_OBJECT_CONTEXT_CLEANUP CmvadrEvtDriverContextCleanup;
