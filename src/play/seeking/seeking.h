#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "navigation/meshes/mesh/mesh.h"
#include "play/minds/minds.h"
#include "play/tilewalking/tilewalking.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"

#define SEEKING_RINGS 3
#define SEEKING_WAYS 12
#define SEEKING_APART 5.0f
#define SEEKING_EYES 1.4f
#define SEEKING_A_TICK 4

namespace play {

	struct seeking_place {

		stock::vector3 at;
		float score = 0.0f;

	};

	enum class seeking_kind : uint8_t {

		FREE,
		NOWHERE,
		MESH,
		TILES

	};

	struct seeking_ground {

		seeking_kind kind = seeking_kind::FREE;
		navigation::mesh_view view;
		stock::list < tilewalking_ground > grounds;
		int32_t ground = -1;
		stock::list < uint8_t > reached;

	};

	void seeking_step ( world::world& in, float step );

	bool seeking_find ( world::world& in, world::entity one, const mind_node& how, const stock::list < world::entity >& others, lathe::mind& now );

	void seeking_begin ( world::world& in, world::entity one, seeking_ground& out );

	world::entity seeking_mesh ( world::world& in, const lathe::nav_agent_3d& agent );

	void seeking_flood ( const tilewalking_ground& ground, int32_t from, stock::list < uint8_t >& out );

	bool seeking_stands ( const seeking_ground& ground, stock::vector3& at );

	bool seeking_near ( const seeking_ground& ground, stock::vector3 at );

	bool seeking_take ( world::world& in, world::entity one, const mind_node& how, lathe::mind& now );

	void seeking_leave ( world::world& in, world::entity one, world::entity but );

	bool seeking_holds ( world::world& in, world::entity one );

}