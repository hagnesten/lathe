#pragma once

#include "stock/essentials/integers/integers.h"

#define CATALOG_VALUES_MOST 8
#define CATALOG_KINDS 16

namespace sound {

	enum class effect_kind : int32_t {

		NONE,
		LOW_PASS,
		HIGH_PASS,
		BAND_PASS,
		PEAK,
		LOW_SHELF,
		HIGH_SHELF,
		COMPRESSOR,
		REVERB,
		DELAY,
		CHORUS,
		DISTORTION,
		PITCH,
		ROOM,
		CONVOLUTION,
		BLOCK

	};

	struct effect_parameter {

		const char* name = "";
		const char* unit = "";
		float least = 0.0f;
		float most = 0.0f;
		float usual = 0.0f;

	};

	struct effect_about {

		const char* name = "";
		bool keyed = false;
		int32_t count = 0;
		effect_parameter parameters [ CATALOG_VALUES_MOST ];
		bool filed = false;
		bool coded = false;

	};

	extern const effect_about catalog_effects [ CATALOG_KINDS ];

	const effect_about& catalog_about ( effect_kind kind );

	effect_kind catalog_named ( const char* name );

	int32_t catalog_parameter ( effect_kind kind, const char* name );

	void catalog_usual ( effect_kind kind, float* values );

	float catalog_fit ( effect_kind kind, int32_t parameter, float value );

}