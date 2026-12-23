#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/transforms/transforms.h"
#include "stock/math/vectors/vectors.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"
#include "physics/geometry/frames/frames.h"
#include "play/sharing/sharing.h"
#include "sdk/lathe/lathe.h"

#define ENCLOSING_RECORD_BYTES 128
#define ENCLOSING_STIR 0.02f
#define ENCLOSING_FOLLOWED 2u

namespace play {

	struct enclosing_record {

		uint64_t key = 0;
		stock::vector3d place;
		stock::quaternion turn;
		stock::vector3 velocity;
		stock::vector3 spin;
		stock::vector3 speeding;
		stock::vector3 spinning_up;
		stock::vector3 stirred_pull;
		stock::vector3 stirred_spin;
		uint32_t followed = 0;
		uint32_t spare = 0;

	};

	world::entity enclosing_of ( const world::world& in, world::entity one );

	stock::vector3 enclosing_scale ( const world::world& in, world::entity of );

	world::placed_transform enclosing_place ( const world::world& in, world::entity one );

	world::placed_transform enclosing_seen ( const world::world& in, world::entity from, world::entity which, const stock::list < world::moved_transform >* moved = nullptr );

	stock::vector3d enclosing_point ( const world::world& in, world::entity of, stock::vector3d point );

	stock::vector3d enclosing_point_back ( const world::world& in, world::entity of, stock::vector3d point );

	stock::vector3 enclosing_way ( const world::world& in, world::entity of, stock::vector3 way );

	stock::vector3 enclosing_way_back ( const world::world& in, world::entity of, stock::vector3 way );

	void enclosing_lines ( const world::world& in, world::entity within, int32_t first, stock::list < stock::vector3d >& out );

	int32_t enclosing_find ( const shared_space& of, world::entity which );

	int32_t enclosing_index ( const world::world& in, shared_space& of, world::entity which );

	bool enclosing_keeps ( const world::world& in, const shared_space& of, world::entity one );

	void enclosing_read ( const world::world& in, bool flat, stock::list < enclosing_record >& out );

	void enclosing_ready ( const world::world& in, shared_space& of );

	void enclosing_measure ( world::world& in, shared_space& of, float step );

	void enclosing_follow ( const world::world& in, const shared_space& of, world::entity one, float step, enclosing_record& kept );

	stock::vector3 enclosing_gravity ( const world::world& in, bool flat, world::entity which );

	stock::vector3d enclosing_pull ( const world::world& in, const shared_space& of, world::entity within, stock::vector3d at );

	bool enclosing_motion ( const world::world& in, const shared_space& of, world::entity one, stock::vector3& velocity, stock::vector3& spin );

	void enclosing_put ( world::world& in, world::entity one, world::entity within, stock::vector3d position, stock::quaternion rotation, stock::vector3 scale );

	stock::transform enclosing_drawn ( const world::world& in, world::entity within, stock::vector3d from, const stock::vector3d& origin );

	void enclosing_feel ( const enclosing_record& from, float felt, physics::space_frame& out );

}