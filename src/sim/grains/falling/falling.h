#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "jobs/pool/pool.h"
#include "sim/grains/kinds/kinds.h"

#define FALLING_CHUNK 64
#define FALLING_HEAD 16
#define FALLING_RECT 4
#define FALLING_SIDE_MOST 8192
#define FALLING_REACH_MOST 16
#define FALLING_LOOK 28
#define FALLING_KIND 0xFFu
#define FALLING_TINT_SHIFT 8
#define FALLING_TINT_MASK 7u
#define FALLING_STAMP 0x800u
#define FALLING_RIGHT 0x1000u
#define FALLING_CALM 0xE000u
#define FALLING_CALM_ONE 0x2000u
#define FALLING_LIFE 0xFF0000u
#define FALLING_LIFE_ONE 0x10000u
#define FALLING_SPEED_SHIFT 24
#define FALLING_BESIDE 9

namespace sim {

	struct falling_meeting {

		uint8_t other = 0;
		uint8_t becomes = 0;
		uint8_t other_becomes = 0;
		uint32_t chance = 0;

	};

	struct falling_kind {

		kind_form form = kind_form::GAS;
		uint8_t becomes = 0;
		bool rises = false;
		float weight = 0.0f;
		uint32_t flow = 0;
		uint32_t slip = 256;
		uint32_t life_every = 0;
		uint32_t life_least = 0;
		uint32_t life_spread = 1;
		int32_t meeting_first = 0;
		int32_t meeting_count = 0;
		uint32_t color_count = 1;
		uint32_t colors [ 1 + FALLING_TINT_MASK ] = { };

	};

	struct falling_rules {

		falling_kind kinds [ 1 + FALLING_KIND ];
		int32_t kind_count = 0;
		stock::list < falling_meeting > meetings;
		uint32_t pull = 0;

	};

	struct falling_field {

		uint32_t* cells = nullptr;
		uint8_t* rects = nullptr;
		int32_t width = 0;
		int32_t height = 0;
		int32_t across = 0;
		int32_t up = 0;
		uint32_t step = 0;
		uint32_t history = 0;

	};

	struct falling_work {

		falling_field field;
		const falling_rules* rules = nullptr;
		uint8_t* marks = nullptr;
		uint32_t stamp = 0;

	};

	struct falling_chunk {

		const falling_work* work = nullptr;
		int32_t x = 0;
		int32_t y = 0;
		int32_t low_x = FALLING_CHUNK;
		int32_t low_y = FALLING_CHUNK;
		int32_t high_x = 0;
		int32_t high_y = 0;

	};

	struct falling_place {

		int32_t x = 0;
		int32_t y = 0;
		uint32_t cell = 0;
		uint32_t random = 0;

	};

	falling_rules falling_compile ( const grain_kit& kit, float cells_a_meter, float gravity, float rate );

	int64_t falling_bytes ( int32_t width, int32_t height );

	void falling_clear ( uint8_t* bytes, int32_t width, int32_t height );

	bool falling_open ( uint8_t* bytes, int64_t size, falling_field& out );

	void falling_note ( uint8_t* bytes, uint32_t step, uint32_t history );

	uint32_t falling_random ( uint32_t step, int32_t x, int32_t y );

	uint32_t falling_fresh ( const falling_rules& rules, uint32_t kind, uint32_t random );

	void falling_wake ( const falling_field& field, int32_t x, int32_t y );

	bool falling_fill ( uint8_t* bytes, int64_t size, const falling_rules& rules, const stock::list < uint8_t >& kinds );

	int32_t falling_paint ( uint8_t* bytes, int64_t size, const falling_rules& rules, float x, float y, float radius, uint32_t kind, bool over );

	bool falling_step ( uint8_t* bytes, int64_t size, const falling_rules& rules, jobs::pool* on );

	bool falling_settle ( const falling_work& work );

	void falling_chunk_run ( const falling_work& work, int32_t across, int32_t up );

	void falling_mark ( falling_chunk& chunk, int32_t x, int32_t y );

	void falling_mark_beside ( const falling_chunk& chunk, int32_t x, int32_t y );

	bool falling_lives ( falling_chunk& chunk, falling_place& at );

	bool falling_meets ( falling_chunk& chunk, const falling_place& at );

	bool falling_passes ( const falling_work& work, const falling_kind& kind, int32_t x, int32_t y );

	void falling_swap ( falling_chunk& chunk, const falling_place& at, int32_t x, int32_t y, uint32_t cell );

	bool falling_drops ( falling_chunk& chunk, const falling_place& at );

	bool falling_slides ( falling_chunk& chunk, const falling_place& at );

	void falling_flows ( falling_chunk& chunk, const falling_place& at );

	void falling_drifts ( falling_chunk& chunk, const falling_place& at );

	int32_t falling_kinds_count ( const falling_field& field, uint32_t kind );

	int32_t falling_awake ( const falling_field& field );

	void falling_colors ( const falling_field& field, const falling_rules& rules, stock::list < uint8_t >& rgba );

}