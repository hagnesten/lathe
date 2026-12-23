#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/mtlx/surfaces/surfaces.h"

#define SWATCHES_WORDS 47

namespace models {

	enum class swatch_role : int32_t {

		NONE,
		COLOR,
		BUMPS,
		BUMPS_DOWN,
		ROUGH,
		GLOSS,
		METAL,
		SHADE,
		PACKED,
		GLOW,
		OPACITY,
		HEIGHT,
		COUNT

	};

	struct swatch_word {

		const char* word = nullptr;
		swatch_role role = swatch_role::NONE;

	};

	struct swatch_name {

		stock::text stem;
		swatch_role role = swatch_role::NONE;

	};

	struct swatch_set {

		stock::text stem;
		stock::text files [ static_cast < int32_t > ( swatch_role::COUNT ) ];

	};

	extern const swatch_word swatch_words [ SWATCHES_WORDS ];

	extern const char* const swatch_role_names [ static_cast < int32_t > ( swatch_role::COUNT ) ];

	swatch_name swatches_name ( const stock::text& path );

	bool swatches_break ( char letter );

	bool swatches_size ( const stock::text& word );

	swatch_role swatches_role ( const stock::text& word );

	void swatches_gather ( const stock::list < stock::text >& paths, stock::list < swatch_set >& out );

	stock::text swatches_said ( const swatch_set& of );

	bool swatches_whole ( const swatch_set& of );

	void swatches_make ( const swatch_set& from, mtlx_look& out );

}