#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/names/names.h"
#include "stock/threading/atomic/atomic.h"
#include "graphics/shrouding/shrouding.h"
#include "graphics/solids/solids.h"

#define BATCH_PLANES 6
#define BATCH_MATERIALS_MOST 1024
#define BATCH_ERROR_PIXELS 0.25f
#define BATCH_LAYERS_ALL 0xffffffffu

namespace graphics {

	extern stock::atomic < uint64_t > batch_changes;

	struct solid_spot {

		double place [ 3 ] = { 0.0, 0.0, 0.0 };
		float radius = 0.0f;
		solid shape = solid::CUBE;
		int16_t material = 0;
		uint8_t layer = 0;

	};

	struct solid_look {

		float turn [ 9 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float own [ 4 ] = { };
		float metal = 0.0f;
		float rough = 0.5f;
		uint32_t layers = 1;
		int32_t order = 0;

	};

	struct solid_block {

		uint64_t source = 0;
		uint32_t stamp = 0;
		uint64_t change = 0;
		int32_t first = -1;
		int32_t room = 0;
		bool moving = false;
		stock::list < solid_spot > spots;
		stock::list < solid_look > looks;

	};

	struct solid_batch {

		stock::list < solid_block > blocks;
		stock::list < stock::name > materials;
		stock::list < stock::name > asked;
		int32_t used = 0;
		int32_t rooms = 0;
		uint64_t serial = 0;
		uint64_t change = 0;

	};

	struct solid_beyond {

		float planes [ BATCH_PLANES ] [ 4 ] = { };
		int32_t count = 0;
		int64_t* told = nullptr;

	};

	struct ground_part;

	struct solid_cut {

		float planes [ BATCH_PLANES ] [ 4 ] = { };
		float eye [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float slack = 0.0f;
		float slack_far = 0.0f;
		float reach = 0.0f;
		float flatness [ SOLIDS_LEVELS ] = { };
		uint32_t sees = BATCH_LAYERS_ALL;
		const shroud* hides = nullptr;
		const solid_beyond* beyond = nullptr;
		const stock::list < bool >* only = nullptr;
		const ground_part* part = nullptr;

	};

	struct solid_group {

		stock::list < uint32_t > found [ SOLIDS_LEVELS ] [ SOLIDS_COUNT ];
		int32_t total = 0;

	};

	struct solid_picks {

		stock::list < solid_group > groups;
		int32_t total = 0;

	};

	uint64_t batches_change ( );

	void batches_lay ( solid_batch& of );

	int32_t batches_count ( const solid_batch& of );

	int32_t batches_material ( solid_batch& of, stock::name path );

	const solid_block* batches_block ( const solid_batch& of, uint32_t row );

	void batches_cut ( const float* matrix, const float* eye, float pixels_high, solid_cut& out );

	bool batches_seen ( const solid_cut& cut, const float* middle, float radius );

	int32_t batches_level ( const solid_cut& cut, solid shape, float radius, float away );

	void batches_pick ( const solid_batch& from, const double* origin, const solid_cut& cut, solid_picks& out );

	void batches_shroud ( const solid_batch& from, const double* origin, const solid_cut& cut, const stock::list < bool >& walls, shroud& out );

}