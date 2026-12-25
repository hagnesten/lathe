#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/settings/defaults/defaults.h"
#include "fonts/writing/trimming/trimming.h"

#define LETTERS_SETS 15
#define LETTERS_GAME "game"

namespace content {

	struct letter_set {

		const char* name = nullptr;
		uint32_t first = 0;
		uint32_t last = 0;

	};

	extern const letter_set letter_sets [ LETTERS_SETS ];

	void letters_named ( const stock::text& name, stock::list < fonts::trimming_span >& out );

	void letters_typed ( const stock::text& typed, stock::list < fonts::trimming_span >& out );

	bool letters_cook ( const uint8_t* bytes, int64_t size, const stock::list < settled_setting >& settled, stock::list < uint8_t >& out, stock::text& why );

}