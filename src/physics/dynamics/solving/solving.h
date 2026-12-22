#pragma once

#include "stock/essentials/integers/integers.h"
#include "jobs/pool/pool.h"
#include "physics/dynamics/space/space.h"

#define SOLVING_BODIES 64
#define SOLVING_GROUPS 4
#define SOLVING_JOINTS 8

namespace physics {

	struct solve_step {

		float whole = 0.0f;
		float small = 0.0f;
		float inverse = 0.0f;
		float turn_most = 0.0f;
		lane_softness contact;
		softness joint;

	};

	void solving_run ( space& in, float step, jobs::pool* workers );

	void solving_motions ( space& in );

	void solving_contacts ( space& in );

	void solving_joints ( space& in );

	void solving_stages ( space& in );

	void solving_add ( space& in, solve_work work, int32_t from, int32_t count, int32_t grain, bool use_bias = false );

	void solving_add_joints ( space& in, solve_work work, solve_work gears, bool use_bias = false );

	void solving_add_contacts ( space& in, solve_work work, bool use_bias = false );

	void solving_do ( space& in, const solve_step& step, const solve_stage& stage, int32_t from, int32_t to );

	void solving_pull ( const space& in, const solve_step& step, motion& one );

	void solving_turn ( const space_frame& of, uint32_t locks, float step, motion& one );

	void solving_ready ( space& in, const solve_step& step, int32_t group );

	void solving_finish ( space& in, float step, const motion& state );

}