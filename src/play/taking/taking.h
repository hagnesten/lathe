#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/shared/shared.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "world/links/transforms/transforms.h"
#include "physics/soft/softness/softness.h"
#include "physics/soft/tearing/tearing.h"
#include "physics/takes/takes.h"
#include "sdk/lathe/lathe.h"

#define TAKING_SYSTEM "lathe_takes"
#define TAKING_PLACES "lathe_take_places"

namespace play {

	struct taking_kept {

		stock::text full;
		stock::text problem;
		stock::shared < physics::take > made;

	};

	struct taking_shelf {

		stock::spin guard;
		stock::list < taking_kept >* open = nullptr;

	};

	extern taking_shelf taking_now;

	struct taking_one {

		world::entity one;
		world::entity within;
		lathe::take_3d what;
		stock::shared < physics::take > made;
		double before = 0.0;
		double now = 0.0;

	};

	struct taking_row {

		world::entity one;
		lathe::taken_3d what;

	};

	void taking_add ( world::schedule& plan, const world::type_registry* types );

	void taking_tick ( world::system_context& context );

	void taking_places ( world::system_context& context );

	bool taking_find ( const char* path, stock::shared < physics::take >& out, stock::text& why );

	void taking_forget ( const char* path );

	void taking_close ( );

	bool taking_look_up ( const world::world& in, world::entity one, taking_one& out );

	void taking_span ( const taking_one& of, double& first, double& last );

	void taking_begin ( world::world& in, taking_one& of );

	bool taking_advance ( taking_one& of, double step );

	void taking_gather ( const world::world& in, stock::list < taking_row >& out );

	world::entity taking_entity ( const world::world& in, world::entity root, const stock::text& path );

	stock::text taking_name ( const world::world& in, world::entity one );

	stock::text taking_path ( const world::world& in, world::entity root, world::entity one );

	int32_t taking_same_before ( const world::world& in, world::entity above, world::entity one );

	bool taking_pose ( const taking_one& of, int32_t track, double at, stock::vector3d& position, stock::quaternion& rotation );

	void taking_drive ( world::world& in, const taking_one& of, const taking_row& row, double step );

	void taking_break ( world::world& in, const taking_one& of, const taking_row& row );

	void taking_pieces ( world::world& in, const taking_one& of, const stock::list < taking_row >& rows );

	void taking_let_go ( world::world& in, const taking_one& of, const stock::list < taking_row >& rows );

	void taking_put ( world::world& in, world::entity one, world::entity by, int32_t track, lathe::taken_kind kind );

	bool taking_moved ( const world::world& in, world::entity one, stock::vector3d position, stock::quaternion rotation );

	bool taking_soft ( const world::world& in, world::entity one, int32_t rest, float step, physics::soft_state& state, physics::soft_rips& rips );

}