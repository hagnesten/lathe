#pragma once

#include "stock/containers/list/list.h"

namespace code {

	struct flow_graph {

		stock::list < stock::list < int32_t > > successors;
		stock::list < stock::list < int32_t > > predecessors;
		stock::list < int32_t > order;
		stock::list < int32_t > number;
		stock::list < int32_t > dominator;

	};

	struct flow_loop {

		int32_t header = -1;
		int32_t parent = -1;
		int32_t depth = 1;

	};

	struct flow_loops {

		stock::list < flow_loop > loops;
		stock::list < int32_t > of;

	};

	void graph_order ( flow_graph& out, int32_t entry );

	void graph_dominators ( flow_graph& out, int32_t entry );

	int32_t graph_meet ( const flow_graph& graph, int32_t a, int32_t b );

	bool graph_dominates ( const flow_graph& graph, int32_t a, int32_t b );

	void graph_loops ( const flow_graph& graph, flow_loops& out );

	int32_t graph_depth ( const flow_loops& loops, int32_t block );

	bool graph_holds ( const flow_loops& loops, int32_t loop, int32_t block );

}