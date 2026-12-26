#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "play/minds/minds.h"
#include "play/telling/telling.h"
#include "sdk/lathe/lathe.h"
#include "world/schedule/schedule.h"
#include "world/world/world.h"

#define DECIDING_SYSTEM "lathe_deciding"
#define DECIDING_STEP ( 1.0 / 60.0 )
#define DECIDING_INSIDE_MOST 8
#define DECIDING_MOVED 0.25f

namespace play {

	struct decided_file {

		stock::text path;
		stock::text full;
		stock::list < stock::text > sources;
		mind_tree made;
		mind_tree plain;
		stock::list < int32_t > places;
		stock::text problem;
		bool told = false;

	};

	struct deciding_shelf {

		stock::list < decided_file* > files;

	};

	struct deciding_hold {

		deciding_shelf* open = nullptr;
		stock::spin guard;

	};

	extern deciding_hold deciding_now;

	const decided_file* deciding_find ( const char* path );

	bool deciding_load ( const stock::text& path, int32_t inside, decided_file& into, mind_tree& out, stock::text& why );

	bool deciding_inside ( int32_t inside, decided_file& into, mind_tree& out, stock::text& why );

	void deciding_forget ( const stock::text& full );

	void deciding_close ( );

	void deciding_check ( telling_state& telling, const world::world& in );

	void deciding_add ( world::schedule& plan );

	void deciding_tick ( world::system_context& context );

	void deciding_one ( world::world& in, world::entity one, float step, const stock::list < world::entity >& others, int32_t& finds );

	uint32_t deciding_engine ( world::world& in, world::entity one, const mind_node& node, const stock::list < world::entity >& others, int32_t& finds, lathe::mind& now );

	bool deciding_state_read ( const world::world& in, const lathe::mind& of, const mind_tree& tree, mind_state& out );

	void deciding_state_write ( world::world& in, lathe::mind& of, const mind_state& from );

	void deciding_known ( world::world& in, world::entity one, const mind_tree& tree, mind_run& run, const lathe::mind& of );

	void deciding_acts ( mind_run& run, lathe::mind& of );

	void deciding_go ( world::world& in, world::entity one, lathe::vector3 aim, bool going, bool fresh );

	uint32_t deciding_went ( const world::world& in, world::entity one );

	lathe::vector3 deciding_aim ( const world::world& in, const lathe::mind& of );

}