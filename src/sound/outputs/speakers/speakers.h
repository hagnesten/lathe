#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"

#define SPEAKERS_MOST 12
#define SPEAKERS_LAYOUTS 7
#define SPEAKERS_HEADPHONES "headphones"
#define SPEAKERS_DEVICE "device"
#define SPEAKERS_LOW 3
#define SPEAKERS_BEHIND 0.70710678f

namespace sound {

	enum class speaker_ring : int32_t {

		EAR,
		TOP,
		NONE

	};

	struct speaker {

		float angle = 0.0f;
		speaker_ring ring = speaker_ring::EAR;

	};

	struct speaker_layout {

		const char* name = nullptr;
		int32_t channels = 0;
		speaker of [ SPEAKERS_MOST ];

	};

	extern const speaker_layout speakers_layouts [ SPEAKERS_LAYOUTS ];

	const speaker_layout* speakers_named ( const char* name );

	const speaker_layout* speakers_with ( int32_t channels );

	void speakers_place ( const speaker_layout& in, const stock::vector3& toward, float* gains );

	void speakers_ring ( const speaker_layout& in, speaker_ring ring, const stock::vector3& toward, float level, float turned, float* squares );

	void speakers_fold ( int32_t from, int32_t to, float* gains );

	void speakers_fold_one ( const speaker& one, const speaker_layout& to, float* gains );

}