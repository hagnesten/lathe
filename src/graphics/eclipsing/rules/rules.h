#pragma once

#include "stock/essentials/integers/integers.h"

#define RULES_PICTURES_MOST 65536
#define RULES_MODELS_MOST 65536

namespace graphics {

	enum class cull_rule : int32_t {

		CARD,
		SHADOWS,
		LAMPS,
		FADING,
		DEPTH,
		LEDGER,
		SHARED,
		STAYS,
		FLAKES,
		OWN_RAYS,
		OWN_RAYS_ALL,
		CARD_RAYS,
		CROWDS,
		FAR,
		COUNT

	};

	struct cull_rules {

		bool off [ static_cast < int32_t > ( cull_rule::COUNT ) ] = { false, false, false, false, false, true, false, false, false, false, true, false, false, false };
		int32_t pictures = 0;
		int32_t models = 0;

		bool wants ( cull_rule which ) const;

	};

	struct cull_row {

		const char* name = "";
		const char* title = "";
		const char* tip = "";

	};

	extern const cull_row cull_rows [ static_cast < int32_t > ( cull_rule::COUNT ) ];

	bool rules_same ( const cull_rules& a, const cull_rules& b );

	int32_t rules_find ( const char* name );

}