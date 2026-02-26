#pragma once

#include "common.h"

#if defined(CMVADR_PORTCLS)

extern "C" DRIVER_DISPATCH CmvadrCreate;
extern "C" DRIVER_DISPATCH CmvadrClose;
extern "C" DRIVER_DISPATCH CmvadrDeviceControl;

#endif // defined(CMVADR_PORTCLS)
