#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"

#define REACHING_TOLERANCE 1.0e-4
#define REACHING_ITERATIONS_MOST 64
#define REACHING_CHAIN_MOST 16

namespace animation {

	struct reach_goal {

		world::entity effector;
		world::entity target;
		uint32_t kind = 0;
		uint32_t chain = 2;
		uint32_t iterations = 10;
		float weight = 1.0f;
		int32_t order = 0;
		bool flip = false;
		uint64_t key = 0;

	};

	bool reaching_read ( const world::world& in, world::entity one, reach_goal& out );

	void reaching_gather ( world::world& in, stock::list < reach_goal >& out );

	int32_t reaching_solve_all ( world::world& in );

	bool reaching_solve ( world::world& in, const reach_goal& goal );

	bool reaching_two_bone ( world::world& in, const reach_goal& goal, double x, double y );

	bool reaching_ccd ( world::world& in, const reach_goal& goal, double x, double y );

	int32_t reaching_chain ( const world::world& in, world::entity effector, uint32_t length, world::entity* out );

	void reaching_turn ( world::world& in, world::entity bone, float from, float to, float weight );

}