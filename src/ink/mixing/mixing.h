#pragma once

#include "stock/essentials/integers/integers.h"
#include "ink/drawing/drawing.h"

#define MIXING_KINDS 16

namespace ink {

	extern const char* const mixing_names [ MIXING_KINDS ];

	bool mixing_named ( const char* name, mix_kind& out );

	float mixing_light ( const float* color );

	void mixing_lit ( float* color, float light );

	void mixing_strong ( const float* color, float strength, float* out );

	float mixing_strength ( const float* color );

	float mixing_one ( mix_kind how, float under, float above );

	void mixing_colors ( mix_kind how, const float* under, const float* above, float* out );

	void mixing_lay ( mix_kind how, const float* above, float share, float* to );

}