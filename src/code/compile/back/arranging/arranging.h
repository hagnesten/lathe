#pragma once

#include "code/compile/back/machine/machine.h"
#include "code/compile/middle/graph/graph.h"

#define ARRANGING_MOST_JUMPS 8
#define ARRANGING_MOST_REPEATED 6

namespace code {

	struct arranging_state {

		machine_function* into = nullptr;
		flow_graph graph;
		flow_loops loops;
		stock::list < int32_t > waiting;
		stock::list < int32_t > cursor;
		stock::list < int32_t > place;
		stock::list < int32_t > order;

	};

	void arranging_run ( machine_function& into );

	void arranging_close ( machine_function& into );

	void arranging_shorten ( machine_function& into );

	void arranging_study ( arranging_state& s );

	void arranging_turn ( arranging_state& s );

	bool arranging_repeats ( const machine_block& block );

	void arranging_choose ( arranging_state& s );

	int32_t arranging_next ( arranging_state& s, int32_t block );

	void arranging_move ( arranging_state& s );

}