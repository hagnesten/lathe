#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "play/sharing/sharing.h"
#include "play/strands/strands.h"

#define ROPING_PIECE_KEY 0x80000000u

namespace play {

	void roping_follow ( const world::world& in, shared_space& of );

	void roping_enter ( const world::world& in, shared_space& of );

	void roping_leave ( world::world& in, shared_space& of );

	void roping_gather ( const world::world& in, bool flat, stock::list < world::entity >& out );

	void roping_place ( const world::world& in, shared_space& of, shared_rope& rope, world::entity one, const strand_settings& how );

	void roping_take_out ( shared_space& of, shared_rope& rope );

	void roping_let_go ( shared_space& of, shared_rope& rope );

	bool roping_cut ( strand& of, float at );

	int32_t roping_holder ( const world::world& in, shared_space& of, world::entity one, int32_t frame, stock::vector3 block );

	void roping_join ( const world::world& in, shared_space& of, shared_rope& rope, world::entity one, const strand_settings& how, bool wake );

	void roping_part ( shared_space& of, const shared_rope& rope, stock::vector3 tie, bool far );

	void roping_link ( shared_space& of, const shared_rope& rope, const strand_settings& how, int32_t piece, const int32_t* bodies, const stock::vector3* anchors, const physics::joint_memory& memory );

	void roping_keep ( world::world& in, shared_space& of, shared_rope& rope );

	void roping_tell ( world::world& in, bool flat, world::entity one, float force );

}