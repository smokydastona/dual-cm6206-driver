#include "wavertfilter_game.h"

#if defined(CMVADR_ENABLE_KS_DESCRIPTORS)

#include <ks.h>
#include <ksmedia.h>

#include "cmvadr_guids.h"

// The following symbols are typically provided by the SysVAD WaveRT implementation.
extern KSPIN_DISPATCH WaveRTPinDispatch;
extern KSAUTOMATION_TABLE WaveRTPinAutomation;
extern PKSDATARANGE* PinDataRanges;
extern const KSFILTER_DISPATCH WaveRTFilterDispatch;
extern const KSAUTOMATION_TABLE WaveRTFilterAutomation;

static const GUID WaveRTCategories_Game[] =
{
	KSCATEGORY_AUDIO,
	KSCATEGORY_RENDER,
};

KSPIN_DESCRIPTOR_EX WaveRTPinDescriptors_Game[1] =
{
	{
		&WaveRTPinDispatch,
		&WaveRTPinAutomation,
		{
			0,                      // InterfacesCount
			nullptr,                // Interfaces
			0,                      // MediumsCount
			nullptr,                // Mediums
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

KSFILTER_DESCRIPTOR WaveRTFilterDescriptor_Game =
{
	&WaveRTFilterDispatch,
	&WaveRTFilterAutomation,
	KSFILTER_DESCRIPTOR_VERSION,
	0,
	nullptr,
	SIZEOF_ARRAY(WaveRTPinDescriptors_Game),
	WaveRTPinDescriptors_Game,
	SIZEOF_ARRAY(WaveRTCategories_Game),
	WaveRTCategories_Game,
	0,
	nullptr,
	0,
	nullptr,
	nullptr
};

// NOTE: SysVAD forks often provide richer descriptors (nodes/topology connections).
// This minimal descriptor is sufficient for a simple render endpoint skeleton.

// TODO: Provide WaveRTFilterDispatch/WaveRTFilterAutomation and pin descriptors.
// TODO: Ensure KSNAME_CMVADR_GAME matches INF strings.

// Example (template):
// DEFINE_KSFILTER_DESCRIPTOR(WaveRTFilterDescriptor_Game)
// {
//     &WaveRTFilterDispatch,
//     &WaveRTFilterAutomation,
//     KSFILTER_DESCRIPTOR_VERSION,
//     0,
//     &KSNAME_CMVADR_GAME,
//     DEFINE_KSFILTER_PIN_DESCRIPTORS(WaveRTPinDescriptors_Game),
//     DEFINE_KSFILTER_CATEGORIES(KSCATEGORY_AUDIO),
//     DEFINE_KSFILTER_NODE_DESCRIPTORS_NULL,
//     DEFINE_KSFILTER_CONNECTIONS_NULL,
//     NULL
// };

#endif
