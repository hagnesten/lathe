#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/characters/linking/linking.h"
#include "stock/containers/list/list.h"
#include "fonts/file/face/face.h"
#include "fonts/text/ordering/ordering.h"

#define SHAPING_DEPTH_MOST 8
#define SHAPING_CONTEXT_MOST 64
#define SHAPING_WORK_MOST 200000
#define SHAPING_GROWTH_MOST 8
#define SHAPING_ROOM 64
#define SHAPING_EXTENSION 7
#define SHAPING_REVERSED 8
#define SHAPING_SKIP_BASES 0x0002
#define SHAPING_SKIP_JOINED 0x0004
#define SHAPING_SKIP_MARKS 0x0008
#define SHAPING_MARK_SET 0x0010
#define SHAPING_NO_FEATURE 0xFFFF
#define SHAPING_REQUIRED 0u

namespace fonts {

	enum class glyph_class : uint8_t {

		NONE,
		BASE,
		JOINED,
		MARK,
		PIECE

	};

	struct shaped_glyph {

		uint32_t glyph = 0;
		int32_t source = 0;
		int32_t parts = 1;
		int32_t part = 0;
		int32_t start = 0;
		int32_t syllable = 0;
		uint32_t wants = 0;
		uint32_t code = 0;
		letter_place place = letter_place::BASE;
		stock::letter_form form = stock::letter_form::NONE;

	};

	struct shaping_rule {

		int32_t lookup = 0;
		uint32_t wants = 0;
		stock::letter_form form = stock::letter_form::NONE;

	};

	struct shaping_run {

		const face* font = nullptr;
		stock::list < shaped_glyph > glyphs;
		int32_t work = 0;
		int32_t most = 0;
		bool bounded = false;
		bool keeps_widths = false;
		bool widens_marks = false;

	};

	struct shaping_fit {

		int32_t places [ SHAPING_CONTEXT_MOST ] = { };
		int32_t count = 0;
		int64_t actions = 0;
		int32_t acts = 0;

	};

	int32_t shaping_coverage ( const view& table, uint32_t glyph );

	int32_t shaping_class ( const view& table, uint32_t glyph );

	glyph_class shaping_glyph_class ( const face& font, uint32_t glyph );

	bool shaping_skips ( const face& font, const view& lookup, uint32_t glyph );

	int32_t shaping_on ( const shaping_run& run, const view& lookup, int32_t at );

	int32_t shaping_back ( const shaping_run& run, const view& lookup, int32_t at );

	int64_t shaping_language ( const view& table, uint32_t script );

	void shaping_rules ( const view& table, uint32_t script, uint32_t feature, stock::letter_form form, stock::list < shaping_rule >& out );

	void shaping_order ( stock::list < shaping_rule >& rules );

	view shaping_lookup ( const view& table, int32_t index );

	view shaping_part ( const view& lookup, int32_t index, int32_t extension, int32_t& kind );

	bool shaping_substitute ( shaping_run& run, int32_t index, int32_t at, int32_t depth, int32_t& next );

	bool shaping_single ( shaping_run& run, const view& part, int32_t at );

	bool shaping_many ( shaping_run& run, const view& part, int32_t at, int32_t& next );

	bool shaping_other ( shaping_run& run, const view& part, int32_t at );

	bool shaping_joined ( shaping_run& run, const view& lookup, const view& part, int32_t at );

	bool shaping_reversed ( shaping_run& run, const view& lookup, const view& part, int32_t at );

	bool shaping_context ( const shaping_run& run, const view& lookup, const view& part, bool chained, int32_t at, shaping_fit& out );

	bool shaping_matches ( const view& part, int32_t form, int32_t list, uint32_t wanted, uint32_t glyph );

	bool shaping_rule_fits ( const shaping_run& run, const view& lookup, const view& part, const view& rule, int32_t form, bool chained, int32_t at, shaping_fit& out );

	void shaping_act ( shaping_run& run, const view& part, shaping_fit& fit, int32_t depth, int32_t& next );

	bool shaping_allows ( const stock::list < shaping_rule >& rules, int32_t from, int32_t to, const shaped_glyph& one );

	void shaping_feature ( shaping_run& run, uint32_t script, uint32_t feature, uint32_t wants );

	void shaping_stage ( shaping_run& run, stock::list < shaping_rule >& rules );

	bool shaping_script_needs ( uint32_t script );

	bool shaping_needed ( const uint32_t* codes, int32_t count );

	void shaping_glyphs ( const face& font, const uint32_t* codes, int32_t count, uint32_t script, shaping_run& out );

}