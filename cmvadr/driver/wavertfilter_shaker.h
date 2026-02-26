#pragma once

// Placeholder for KS filter descriptor for Shaker endpoint.
// Enable and wire into your SysVAD fork when ready.

// #define CMVADR_ENABLE_KS_DESCRIPTORS 1

#if defined(CMVADR_ENABLE_KS_DESCRIPTORS)

#include <ks.h>

extern KSPIN_DESCRIPTOR_EX WaveRTPinDescriptors_Shaker[1];
extern KSFILTER_DESCRIPTOR WaveRTFilterDescriptor_Shaker;

#endif
