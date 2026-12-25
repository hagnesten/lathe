#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/characters/mirrors/mirrors.h"
#include "stock/containers/list/list.h"

#define SIDING_DEEPEST 125
#define SIDING_BRACKETS 63
#define SIDING_AUTO -1

namespace stock {

	enum class side_kind : uint8_t {

		LEFT,
		RIGHT,
		ARABIC,
		NUMBER,
		NUMBER_SIGN,
		NUMBER_END,
		ARABIC_NUMBER,
		NUMBER_COMMA,
		MARK,
		NOTHING,
		PARAGRAPH,
		SEGMENT,
		SPACE,
		NEUTRAL,
		LEFT_INSIDE,
		LEFT_FORCED,
		RIGHT_INSIDE,
		RIGHT_FORCED,
		INSIDE_END,
		LEFT_APART,
		RIGHT_APART,
		FIRST_APART,
		APART_END,
		COUNT

	};

	struct siding_entry {

		uint8_t level = 0;
		side_kind forced = side_kind::NEUTRAL;
		bool apart = false;

	};

	struct siding_run {

		int32_t first = 0;
		int32_t last = 0;

	};

	struct siding_bracket {

		int32_t open = 0;
		int32_t close = 0;

	};

	struct siding_state {

		const uint32_t* codes = nullptr;
		int32_t count = 0;
		uint8_t base = 0;
		list < side_kind > first;
		list < side_kind > kinds;
		list < int32_t > partner;
		list < uint8_t > levels;
		list < int32_t > kept;
		list < int32_t > sequence;

	};

	side_kind siding_kind ( uint32_t code );

	bool siding_starts_apart ( side_kind kind );

	bool siding_is_dropped ( side_kind kind );

	bool siding_is_neutral ( side_kind kind );

	const mirror_pair* siding_mirror ( uint32_t code );

	uint32_t siding_mirrored ( uint32_t code );

	bool siding_needed ( const uint32_t* codes, int32_t count );

	int32_t siding_first_strong ( const siding_state& state, int32_t from, int32_t to );

	void siding_pair ( siding_state& state );

	void siding_nest ( siding_state& state );

	void siding_weigh ( siding_state& state, side_kind before );

	void siding_bracket_pairs ( const siding_state& state, list < siding_bracket >& out );

	void siding_bracket_set ( siding_state& state, int32_t at, side_kind to );

	void siding_settle_brackets ( siding_state& state, side_kind before, side_kind inside );

	void siding_settle ( siding_state& state, side_kind before, side_kind after, side_kind inside );

	void siding_sequences ( siding_state& state );

	int32_t siding_levels ( const uint32_t* codes, int32_t count, int32_t base, list < uint8_t >& out );

	void siding_end_line ( const uint32_t* codes, int32_t from, int32_t to, int32_t base, list < uint8_t >& levels );

	void siding_order ( const list < uint8_t >& levels, int32_t from, int32_t to, list < int32_t >& out );

}