#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "ink/svg/svg.h"

#define SVG_EFFECTS_STEPS_MOST 64
#define SVG_EFFECTS_NUMBERS_MOST 256

namespace ink {

	struct svg_effect_reader {

		effect made;
		stock::list < stock::text > names;
		stock::list < float > reaches;
		fonts::placement where;

	};

	int32_t svg_effects_source ( const svg_effect_reader& to, const char* name );

	float svg_effects_reach ( const svg_effect_reader& to, int32_t which );

	void svg_effects_pair ( const svg_reader& reader, int32_t node, const char* name, float fallback, float* out );

	void svg_effects_numbers ( const char* letters, stock::list < float >& out );

	void svg_effects_add ( svg_effect_reader& to, const effect_step& step, const char* name, float reach );

	void svg_effects_turned ( const svg_effect_reader& to, const float* pair, float* out );

	void svg_effects_flood ( svg_reader& reader, int32_t node, effect_step& out );

	void svg_effects_matrix ( const svg_reader& reader, int32_t node, effect_step& out );

	void svg_effects_curves ( const svg_reader& reader, int32_t node, effect_step& out );

	void svg_effects_step ( svg_reader& reader, int32_t node, int32_t filter, svg_effect_reader& to );

	int32_t svg_effects_read ( svg_reader& reader, int32_t node, const fonts::placement& where );

}