#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/codecs/packing/packing.h"
#include "jobs/pool/pool.h"
#include "jobs/loops/loops.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"
#include "graphics/meshes/meshes.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "animation/skeletal/animators/animators.h"
#include "animation/skeletal/shelf/shelf.h"

#define CHARACTERS_GRAIN 8

namespace play {

	struct character_key {

		uint64_t key = 0;
		world::entity one;

	};

	struct posed_character {

		world::entity one;
		animation::pose posed;

	};

	struct posed_sight {

		stock::list < world::moved_transform > moved;
		stock::list < posed_character > poses;

	};

	struct character_work {

		world::entity one;
		bool poses = true;
		const animation::shelf_model* model = nullptr;
		const animation::machine* made = nullptr;
		animation::animator_input input;
		animation::animator_run run;
		lathe::gesture_3d gesture = { .start = false };
		animation::animator_output out;

	};

	void characters_tick ( world::world& in, float step );

	void characters_repose ( world::world& in );

	void characters_remember ( world::world& in, const stock::list < character_work >& posing );

	void characters_shown ( world::world& in, const character_work& one );

	void characters_gather ( world::world& in, int32_t type, stock::list < world::entity >& out );

	void characters_works ( world::world& in, stock::list < character_work >& out );

	void characters_rooms ( world::world& in, const stock::list < character_work >& works );

	bool characters_work_read ( const world::world& in, world::entity one, character_work& out );

	void characters_work_out ( const character_work& one, animation::animator_scratch& scratch, animation::pose& posed );

	void characters_work_pose ( world::world& in, const character_work& one, animation::animator_scratch& scratch, animation::pose& posed );

	void characters_work_state ( world::world& in, const character_work& one );

	void characters_work_keep ( world::world& in, const character_work& one );

	void characters_work_step ( character_work& one, float step );

	void characters_work_run ( character_work& one, float step );

	void characters_work_gesture ( world::world& in, const character_work& one );

	bool characters_work_write ( const character_work& one, stock::pack_writer& out );

	bool characters_work_take ( character_work& one, stock::pack_reader& from );

	bool characters_state_write ( const world::world& in, world::entity one, stock::pack_writer& out );

	bool characters_state_read ( world::world& in, world::entity one, stock::pack_reader& from );

	void characters_buffer_set ( world::world& in, world::entity one, int32_t type, int32_t offset, const stock::list < uint8_t >& bytes );

	const animation::shelf_model* characters_model ( const world::world& in, world::entity one );

	bool characters_pose_read ( const world::world& in, world::entity one, const animation::skeleton& bones, animation::pose& out, const posed_sight* sight = nullptr );

	uint8_t* characters_pose_room ( world::world& in, world::entity one, int32_t joints, int32_t weights );

	void characters_pose_write ( world::world& in, world::entity one, const animation::pose& posed, posed_sight* sight = nullptr );

	void characters_input_read ( const world::world& in, const uint8_t* cell, animation::animator_input& out );

	void characters_input_write ( world::world& in, world::entity one, const animation::animator_input& from );

	void characters_text_set ( world::world& in, world::entity one, int32_t type, int32_t offset, const stock::text& value );

	void characters_move ( world::world& in, world::entity one, stock::vector3 moved, float share );

	void characters_heard ( world::world& in, world::entity one, const stock::list < animation::animator_heard >& heard );

	bool characters_still ( const world::world& in, world::entity one );

	bool characters_pose_shown ( const world::world& in, world::entity one, animation::pose& out );

	bool characters_pose_moved ( const world::world& in, world::entity one, float back, stock::list < stock::transform >& shown, stock::list < stock::transform >& before );

	void characters_drawn ( const world::world& in, world::entity one, graphics::mesh_item& item );

	template < typename body > void characters_spread ( stock::list < character_work >& works, const body& run ) {

		auto some = [ & ] ( const jobs::piece& part ) {

			animation::animator_scratch scratch;
			animation::pose posed;

			for ( int64_t i = part.begin; i < part.end; i++ )
				run ( works [ static_cast < int32_t > ( i ) ], scratch, posed );

		};

		jobs::pool* crew = jobs::pool_here ( );

		if ( crew )
			jobs::parallel_for ( *crew, works.count ( ), CHARACTERS_GRAIN, some );
		else
			some ( { 0, 0, works.count ( ) } );

	}

}