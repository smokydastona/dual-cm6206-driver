#include "wavertfilter_shaker.h"

#if defined(CMVADR_ENABLE_KS_DESCRIPTORS)

#include <ks.h>
#include <ksmedia.h>

#include "cmvadr_guids.h"

extern KSPIN_DISPATCH WaveRTPinDispatch;
extern KSAUTOMATION_TABLE WaveRTPinAutomation;
extern PKSDATARANGE* PinDataRanges;
extern const KSFILTER_DISPATCH WaveRTFilterDispatch;
extern const KSAUTOMATION_TABLE WaveRTFilterAutomation;

static const GUID WaveRTCategories_Shaker[] =
{
	KSCATEGORY_AUDIO,
	KSCATEGORY_RENDER,
};

KSPIN_DESCRIPTOR_EX WaveRTPinDescriptors_Shaker[1] =
{
	{
		&WaveRTPinDispatch,
		&WaveRTPinAutomation,
		{
			0,
			nullptr,
			0,
			nullptr,
			SIZEOF_ARRAY(PinDataRanges),
			PinDataRanges,
			KSPIN_DATAFLOW_IN,
			KSPIN_COMMUNICATION_SINK,
			&KSNODETYPE_SPEAKER,
			nullptr
		},
		KSPIN_FLAG_RENDERER,
		1, 1,
		nullptr
	}
};

KSFILTER_DESCRIPTOR WaveRTFilterDescriptor_Shaker =
{
	&WaveRTFilterDispatch,
	&WaveRTFilterAutomation,
	KSFILTER_DESCRIPTOR_VERSION,
	0,
	nullptr,
	SIZEOF_ARRAY(WaveRTPinDescriptors_Shaker),
	WaveRTPinDescriptors_Shaker,
	SIZEOF_ARRAY(WaveRTCategories_Shaker),
	WaveRTCategories_Shaker,
	0,
	nullptr,
	0,
	nullptr,
	nullptr
};

// NOTE: SysVAD forks often provide richer descriptors (nodes/topology connections).

// TODO: Provide WaveRTFilterDispatch/WaveRTFilterAutomation and pin descriptors.
// TODO: Ensure KSNAME_CMVADR_SHAKER matches INF strings.

// Example (template):
// DEFINE_KSFILTER_DESCRIPTOR(WaveRTFilterDescriptor_Shaker)
// {
//     &WaveRTFilterDispatch,
//     &WaveRTFilterAutomation,
//     KSFILTER_DESCRIPTOR_VERSION,
//     0,
//     &KSNAME_CMVADR_SHAKER,
//     DEFINE_KSFILTER_PIN_DESCRIPTORS(WaveRTPinDescriptors_Shaker),
//     DEFINE_KSFILTER_CATEGORIES(KSCATEGORY_AUDIO),
//     DEFINE_KSFILTER_NODE_DESCRIPTORS_NULL,
//     DEFINE_KSFILTER_CONNECTIONS_NULL,
//     NULL
// };

#endif
