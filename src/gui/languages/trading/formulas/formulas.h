#pragma once

#include "gui/languages/plurals/plurals.h"
#include "stock/essentials/integers/integers.h"

#define FORMULAS_DEPTH_MOST 64
#define FORMULAS_COUNTS 201
#define FORMULAS_LEVELS 6

namespace gui {

	struct formula_reader {

		const char* letters = "";
		int32_t size = 0;
		int32_t at = 0;
		int32_t depth = 0;
		int64_t count = 0;
		bool fine = true;

	};

	struct formula_sign {

		const char* letters = "";
		int32_t level = 0;

	};

	extern const char* const formulas_rules [ PLURALS_RULES ];

	bool formulas_pick ( const char* letters, int32_t size, int64_t count, int64_t& out );

	int64_t formulas_choice ( formula_reader& reader );

	int64_t formulas_pair ( formula_reader& reader, int32_t level );

	int64_t formulas_value ( formula_reader& reader );

	int64_t formulas_work ( formula_reader& reader, const char* sign, int64_t left, int64_t right );

	const char* formulas_sign ( formula_reader& reader, int32_t level );

	bool formulas_take ( formula_reader& reader, char letter );

	int32_t formulas_forms ( int32_t rule, int32_t* order );

	int32_t formulas_form ( const char* letters, int32_t size, int32_t rule, int32_t index );

}