#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/commands/commands.h"
#include "world/queries/queries.h"
#include "world/schedule/schedule.h"

#define SPLITTING_NONE -1

namespace code {

	struct module_split {

		bool on = false;
		stock::list < world::query_chunk > blocks;
		stock::list < world::command_list > lists;

	};

	void splitting_run ( world::system_context& context );

	void splitting_ready ( world::system_context& context );

	void splitting_block ( const world::system_context& context, int32_t block );

}