#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "world/queries/queries.h"
#include "sdk/lathe/lathe.h"

namespace code {

	typedef int32_t ( *module_entry ) ( lathe::registry* into );

	struct module_system {

		stock::text name;
		void ( *run ) ( lathe::context& at ) = nullptr;
		stock::list < world::query > queries;
		int32_t index = -1;

	};

	struct module_host {

		world::world* in = nullptr;
		world::schedule* plan = nullptr;
		stock::list < module_system* > systems;
		lathe::engine calls;
		stock::text problem;

		module_host ( ) = default;

		module_host ( const module_host& ) = delete;

		module_host& operator = ( const module_host& ) = delete;

		~module_host ( );

	};

	struct module_bridge {

		world::system_context* system = nullptr;
		module_system* owner = nullptr;

	};

	void module_host_start ( module_host& host, world::world& in, world::schedule& plan );

	void module_host_stop ( module_host& host );

	bool module_register ( module_host& host, module_entry entry, stock::text& why );

	module_host* module_host_of ( lathe::registry* into );

	module_bridge* module_bridge_of ( lathe::context* at );

	int32_t module_type_add ( lathe::registry* into, const lathe::type_info* info );

	int32_t module_type_find ( lathe::registry* into, const char* name );

	int32_t module_system_add ( lathe::registry* into, const lathe::system_info* info );

	void module_system_run ( world::system_context& context );

	bool module_chunk_next ( lathe::context* at, int32_t query, int32_t* walk, lathe::chunk_view* out );

	void* module_resource ( lathe::context* at, int32_t type, bool write );

	lathe::entity module_create ( lathe::context* at, const int32_t* types, int32_t count );

	void module_destroy ( lathe::context* at, lathe::entity which );

	void module_add ( lathe::context* at, lathe::entity which, int32_t type, const void* bytes, int32_t size );

	void module_remove ( lathe::context* at, lathe::entity which, int32_t type );

	void module_set ( lathe::context* at, lathe::entity which, int32_t type, const void* bytes, int32_t size );

	void module_emit ( lathe::context* at, int32_t type, const void* bytes, int32_t size );

	const void* module_events ( lathe::context* at, int32_t type, int32_t* count );

	world::entity module_entity ( lathe::entity which );

	lathe::entity module_entity ( world::entity which );

}