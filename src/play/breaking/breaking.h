#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "world/links/transforms/transforms.h"
#include "physics/breaking/shards/shards.h"
#include "play/forming/forming.h"
#include "play/sharing/sharing.h"
#include "sdk/lathe/lathe.h"

#define BREAKING_SYSTEM "lathe_breaking"
#define BREAKING_EDGE 0.01f
#define BREAKING_MASK_WORDS 8
#define BREAKING_ROOM 0.96f
#define BREAKING_LIGHTEST 0.001f
#define BREAKING_SHOT 0.01f

static_assert ( BREAKING_MASK_WORDS * 32 == SHARDS_MOST, "a bit for every piece" );

namespace play {

	struct break_mask {

		uint32_t bits [ BREAKING_MASK_WORDS ] = { };

		bool has ( int32_t piece ) const {

			return ( bits [ piece / 32 ] >> ( piece % 32 ) & 1u ) != 0;

		}

		void add ( int32_t piece ) {

			bits [ piece / 32 ] |= 1u << ( piece % 32 );

		}

	};

	struct break_thing {

		lathe::breakable_3d rule;
		lathe::broken_3d state;
		bool broken = false;
		stock::text model;
		stock::text cuts;
		world::placed_transform placed;
		forming_shards cut;

	};

	struct break_hit {

		world::entity whole;
		world::entity by;
		stock::vector3 block;
		int32_t body = SPACE_NONE;
		int32_t other = SPACE_NONE;
		int32_t zone = -1;
		stock::vector3 point;
		stock::vector3 push;
		float light = 0.0f;
		float impulse = 0.0f;

	};

	struct break_part {

		break_mask held;
		int32_t first = 0;
		int32_t pieces = 0;
		stock::vector3 kick;
		float volume = 0.0f;
		stock::vector3 center;
		bool anchored = false;

	};

	void breaking_add ( world::schedule& plan, const world::type_registry* types );

	void breaking_tick ( world::system_context& context );

	void breaking_watch ( const world::world& in, shared_space& of );

	bool breaking_look_up ( const world::world& in, world::entity one, stock::vector3 scale, break_thing& out );

	bool breaking_state ( const world::world& in, world::entity one, lathe::broken_3d& out );

	bool breaking_cut ( break_thing& of );

	bool breaking_shapes ( const world::world& in, world::entity one, stock::vector3 scale, physics::space& into, stock::list < physics::shape >& out );

	physics::hull breaking_shrunk ( const physics::hull& from );

	uint64_t breaking_hash ( const world::world& in, world::entity one );

	void breaking_hits ( const world::world& in, const shared_space& of, stock::list < break_hit >& out );

	void breaking_blow ( const shared_space& of, int32_t a, int32_t b, stock::vector3 normal, break_hit& out );

	void breaking_zone_hits ( const world::world& in, const shared_space& of, stock::list < break_hit >& out );

	void breaking_strikes ( const world::world& in, const shared_space& of, stock::list < break_hit >& out );

	void breaking_break ( world::world& in, const shared_space& of, const break_hit* hits, int32_t count );

	void breaking_loosen ( const shared_space& of, const break_thing& what, const break_hit& hit, break_mask& out );

	float breaking_share ( const break_thing& what, const physics::shard_piece& piece, const break_hit& hit );

	float breaking_kick ( const break_thing& what, const break_hit& hit, const break_mask& loose, float density, stock::list < stock::vector3 >& kicks );

	bool breaking_held_at ( const break_thing& what, const physics::shard_piece& piece );

	void breaking_parts ( const break_thing& what, bool still, const break_mask& loose, stock::list < break_part >& out );

	void breaking_part_of ( const break_thing& what, const stock::list < int32_t >& pieces, break_part& out );

	void breaking_give_back ( world::world& in, const shared_space& of, int32_t body, world::entity one, float used );

	void breaking_keep ( world::world& in, world::entity one, const break_thing& what, const break_part& part, float density );

	world::entity breaking_spawn ( world::world& in, world::entity from, const break_thing& what, const break_part& part, float density );

	void breaking_show ( world::world& in, world::entity one, const break_mask& held, stock::vector3 hit, bool loose );

	void breaking_mend ( world::world& in, world::entity one );

	world::entity breaking_piece ( world::world& in, world::entity whole, const break_mask& held, stock::vector3d position, stock::quaternion rotation );

	bool breaking_held ( const break_thing& what, const break_mask& held, break_part& out );

	float breaking_volume ( const break_thing& what );

	void breaking_weigh ( world::world& in, world::entity one, float before, float after );

	void breaking_move ( const lathe::rigid_body_3d& whole, const break_thing& what, const break_part& part, lathe::rigid_body_3d& out );

	stock::vector3 breaking_into ( const break_thing& what, stock::vector3d point );

	stock::vector3d breaking_out ( const break_thing& what, stock::vector3 point );

	stock::vector3 breaking_middle ( const break_thing& what );

	lathe::text breaking_text ( world::world& in, const lathe::text& from );

	int64_t breaking_now ( const world::world& in );

	float breaking_age ( const world::world& in, const lathe::broken_3d& state );

	void breaking_clear ( world::world& in, const stock::list < world::entity >& all );

}