#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "workshop/actions/actions.h"
#include "workshop/orbits/orbits.h"

#define REHEARSALS 2
#define REHEARSAL_ANIMATION 0
#define REHEARSAL_MACHINE 1
#define REHEARSAL_SCENE 1u
#define REHEARSAL_STEP ( 1.0 / 60.0 )
#define REHEARSAL_BEHIND_MOST 0.1
#define REHEARSAL_TICKS_MOST 3600
#define REHEARSAL_FLOOR 200.0
#define REHEARSAL_REACH 1.35f
#define REHEARSAL_NEAREST 0.4f
#define REHEARSAL_YAW 0.45f
#define REHEARSAL_PITCH 0.12f
#define REHEARSAL_TURN 57.29577951308232

namespace workshop {

	struct rehearsal {

		world::world* in = nullptr;
		world::schedule plan;
		uint64_t id = 0;
		stock::text source;
		stock::list < uint64_t > outside;
		world::entity hero;
		stock::vector3d seen;
		scene_orbit orbit;
		graphics::scene_keep kept;
		bool on = false;
		bool playing = true;
		bool dragging = false;
		float from_x = 0.0f;
		float from_y = 0.0f;
		double clock = 0.0;
		double owed = 0.0;
		int64_t ticks = 0;
		stock::text problem;

		rehearsal ( ) = default;

		rehearsal ( const rehearsal& ) = delete;

		rehearsal& operator = ( const rehearsal& ) = delete;

		~rehearsal ( );

	};

	void rehearsing_register ( action_registry& registry );

	void rehearsing_gather ( const world::world& in, world::entity root, stock::list < world::entity >& out );

	void rehearsing_links ( const world::world& in, const world::type_record& record, const uint8_t* cell, const stock::list < world::entity >& family, stock::list < uint64_t >& out );

	void rehearsing_outside ( rehearsal& kept, const world::world& from, world::entity one );

	stock::text rehearsing_source ( const world::world& like, const world::world& in, world::entity one, stock::list < uint64_t >& outside );

	void rehearsing_place ( world::world& in, world::entity one, const stock::vector3d& position, const stock::quaternion& rotation, const stock::vector3& scale );

	bool rehearsing_open ( rehearsal& kept, const world::world& from, uint64_t id );

	void rehearsing_close ( rehearsal& kept );

	bool rehearsing_follow ( rehearsal& kept, const world::world& from, uint64_t id );

	void rehearsing_tick ( rehearsal& kept );

	void rehearsing_run ( rehearsal& kept, double now );

	bool rehearsing_copy ( rehearsal& kept, const world::world& from, world::entity one );

	void rehearsing_frame ( rehearsal& kept );

	void rehearsing_pivot ( rehearsal& kept );

	rehearsal* rehearsing_pick ( action_context& at, const action_values& given, action_result& out );

	bool rehearsing_show ( action_context& at, const action_values& given, action_result& out );

	bool rehearsing_play ( action_context& at, const action_values& given, action_result& out );

	bool rehearsing_restart ( action_context& at, const action_values& given, action_result& out );

	bool rehearsing_step ( action_context& at, const action_values& given, action_result& out );

	bool rehearsing_value ( action_context& at, const action_values& given, action_result& out );

	bool rehearsing_look ( action_context& at, const action_values& given, action_result& out );

}