#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/threading/atomic/atomic.h"
#include "graphics/solids/solids.h"

#define BATCH_PLANES 6
#define BATCH_ERROR_PIXELS 0.25f

namespace graphics {

	extern stock::atomic < uint64_t > batch_changes;

	struct solid_spot {

		double place [ 3 ] = { 0.0, 0.0, 0.0 };
		float radius = 0.0f;
		solid shape = solid::CUBE;

	};

	struct solid_look {

		float turn [ 9 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float metal = 0.0f;
		float rough = 0.5f;

	};

	struct solid_block {

		uint64_t source = 0;
		uint32_t stamp = 0;
		bool moving = false;
		stock::list < solid_spot > spots;
		stock::list < solid_look > looks;

	};

	struct solid_batch {

		stock::list < solid_block > blocks;
		int32_t used = 0;
		uint64_t change = 0;

	};

	struct solid_cut {

		float planes [ BATCH_PLANES ] [ 4 ] = { };
		float eye [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float slack = 0.0f;
		float slack_far = 0.0f;
		float flatness [ SOLIDS_LEVELS ] = { };

	};

	struct solid_pick {

		int32_t block = 0;
		int32_t row = 0;

	};

	struct solid_picks {

		stock::list < solid_pick > found [ SOLIDS_LEVELS ] [ SOLIDS_COUNT ];
		int32_t total = 0;

	};

	struct solid_instance {

		float model [ 16 ] = { };
		float color [ 4 ] = { };
		float surface [ 4 ] = { };
		float glow [ 4 ] = { };

	};

	int32_t batches_count ( const solid_batch& of );

	void batches_cut ( const float* matrix, const float* eye, float pixels_high, solid_cut& out );

	int32_t batches_level ( const solid_cut& cut, solid shape, float radius, float away );

	void batches_pick ( const solid_batch& from, const double* origin, const solid_cut& cut, solid_picks& out );

	void batches_write ( const solid_batch& from, const double* origin, const solid_picks& picks, uint8_t* into );

}