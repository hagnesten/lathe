#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "jobs/gang/gang.h"
#include "physics/dynamics/space/space.h"
#include "physics/dynamics/zones/zones.h"
#include "physics/soft/forms/forms.h"
#include "physics/soft/softness/softness.h"

#define FLOWING_REACH 2.0f
#define FLOWING_PASSES 2
#define FLOWING_GRAIN 128
#define FLOWING_EVEN 0.01f
#define FLOWING_PULLS 0.5f
#define FLOWING_CALM 0.2f
#define FLOWING_CALMING 60.0f
#define FLOWING_STRAY 4.0f
#define FLOWING_ROOM 1.1f

namespace physics {

	struct flow_rule {

		soft_rule touch;
		float spacing = 0.1f;
		float density = 1000.0f;
		float thick = 1.0f;
		float cling = 0.0f;

	};

	struct flow_cell {

		int32_t x = 0;
		int32_t y = 0;
		int32_t z = 0;

	};

	struct flow_near {

		int32_t point = 0;
		stock::vector3 slope;
		float weight = 0.0f;

	};

	struct flow_wall {

		int32_t point = 0;
		int32_t body = 0;
		stock::vector3 arm;
		stock::vector3 slope;
		float weight = 0.0f;

	};

	struct flow_edge {

		float weight = 0.0f;
		stock::vector3 slope;
		float held = 0.0f;

	};

	struct flow_block {

		stock::list < flow_near > near;
		stock::list < int32_t > firsts;

	};

	struct flow_run {

		soft_run soft;
		soft_form form;
		jobs::gang gang;
		stock::list < flow_cell > cells;
		stock::list < int32_t > counts;
		stock::list < int32_t > sorted;
		stock::list < flow_block > blocks;
		stock::list < flow_wall > walls;
		stock::list < flow_edge > edges;
		stock::list < int32_t > shared;
		stock::list < float > presses;
		stock::list < stock::vector3 > moves;
		float rest = 0.0f;
		float wall = 0.0f;
		float reach = 0.0f;
		float calm = 0.0f;

	};

	float flowing_mass ( const flow_rule& rule );

	void flowing_solve ( const space& in, const flow_rule& rule, const stock::list < zone >& zones, soft_state& of, float step, jobs::pool* workers, flow_run& run );

	bool flowing_open ( soft_state& of, flow_run& run );

	void flowing_ready ( const space& in, const flow_rule& rule, const stock::list < zone >& zones, const soft_state& of, float step, float rate, flow_run& run );

	void flowing_slide ( const space& in, const flow_rule& rule, const soft_state& of, jobs::pool* workers, flow_run& run, int32_t slice );

	void flowing_speed ( const flow_rule& rule, soft_state& of, jobs::pool* workers, flow_run& run );

	void flowing_each ( flow_run& run, jobs::pool* workers, auto work ) {

		jobs::gang_clear ( run.gang );
		jobs::gang_add ( run.gang, run.blocks.count ( ), 1 );
		jobs::gang_run ( run.gang, workers, [ & ] ( int32_t, int32_t block, int32_t ) {

			work ( block );

		} );

	}

	void flowing_measure ( flow_run& run );

	float flowing_beyond ( float apart );

	float flowing_beyond_slope ( float apart );

	flow_cell flowing_cell ( stock::vector3 at, float reach );

	uint32_t flowing_bucket ( const flow_cell& cell );

	void flowing_sort ( flow_run& run );

	void flowing_find_block ( flow_run& run, int32_t block );

	void flowing_walls ( const flow_rule& rule, flow_run& run );

	void flowing_press_block ( flow_run& run, int32_t block );

	void flowing_keep ( const space_settings& settings, soft_state& of, flow_run& run, float step );

	void flowing_move_block ( flow_run& run, int32_t block );

	void flowing_push ( const flow_rule& rule, flow_run& run );

	void flowing_drag ( const flow_rule& rule, flow_run& run );

	void flowing_rub_block ( const flow_rule& rule, const soft_state& of, flow_run& run, int32_t block );

}