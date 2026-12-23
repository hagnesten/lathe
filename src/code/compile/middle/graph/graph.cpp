#include "code/compile/middle/graph/graph.h"

void code::graph_order ( flow_graph& out, int32_t entry ) {

	int32_t count = out.successors.count ( );
	stock::list < int32_t > stack;
	stock::list < int32_t > cursor;
	stock::list < int32_t > left;
	stock::list < uint8_t > seen;

	out.predecessors.clear ( );
	out.predecessors.resize ( count );
	out.order.clear ( );
	out.number.fill ( count, -1 );
	seen.fill ( count, 0 );
	cursor.fill ( count, 0 );
	stack.push ( entry );
	seen [ entry ] = 1;

	while ( !stack.empty ( ) ) {

		int32_t block = stack.back ( );

		if ( cursor [ block ] == out.successors [ block ].count ( ) ) {

			left.push ( block );
			stack.pop ( );

			continue;

		}

		int32_t next = out.successors [ block ] [ cursor [ block ]++ ];

		if ( seen [ next ] )
			continue;

		seen [ next ] = 1;
		stack.push ( next );

	}

	for ( int32_t i = left.count ( ) - 1; i >= 0; i-- ) {

		out.number [ left [ i ] ] = out.order.count ( );
		out.order.push ( left [ i ] );

	}

	for ( int32_t b = 0; b < count; b++ )
		for ( int32_t next : out.successors [ b ] )
			out.predecessors [ next ].push ( b );

}

void code::graph_dominators ( flow_graph& out, int32_t entry ) {

	bool changed = true;

	out.dominator.fill ( out.successors.count ( ), -1 );
	out.dominator [ entry ] = entry;

	while ( changed ) {

		changed = false;

		for ( int32_t i = 1; i < out.order.count ( ); i++ ) {

			int32_t block = out.order [ i ];
			int32_t chosen = -1;

			for ( int32_t before : out.predecessors [ block ] )
				if ( out.dominator [ before ] >= 0 )
					chosen = chosen < 0 ? before : graph_meet ( out, before, chosen );

			changed = changed || out.dominator [ block ] != chosen;
			out.dominator [ block ] = chosen;

		}

	}

}

int32_t code::graph_meet ( const flow_graph& graph, int32_t a, int32_t b ) {

	while ( a != b ) {

		while ( graph.number [ a ] > graph.number [ b ] )
			a = graph.dominator [ a ];

		while ( graph.number [ b ] > graph.number [ a ] )
			b = graph.dominator [ b ];

	}

	return a;

}

bool code::graph_dominates ( const flow_graph& graph, int32_t a, int32_t b ) {

	if ( graph.number [ a ] < 0 || graph.number [ b ] < 0 )
		return false;

	while ( graph.number [ b ] > graph.number [ a ] )
		b = graph.dominator [ b ];

	return a == b;

}

void code::graph_loops ( const flow_graph& graph, flow_loops& out ) {

	stock::list < int32_t > work;

	out.loops.clear ( );
	out.of.fill ( graph.successors.count ( ), -1 );

	for ( int32_t i = graph.order.count ( ) - 1; i >= 0; i-- ) {

		int32_t header = graph.order [ i ];
		int32_t made = out.loops.count ( );

		for ( int32_t before : graph.predecessors [ header ] )
			if ( graph_dominates ( graph, header, before ) )
				work.push ( before );

		if ( work.empty ( ) )
			continue;

		out.loops.emplace ( ).header = header;
		work.push ( header );

		while ( !work.empty ( ) ) {

			int32_t block = work.back ( );
			int32_t outer = out.of [ block ];

			work.pop ( );

			while ( outer >= 0 && out.loops [ outer ].parent >= 0 )
				outer = out.loops [ outer ].parent;

			if ( outer == made || graph.number [ block ] < 0 )
				continue;

			if ( outer < 0 )
				out.of [ block ] = made;
			else
				out.loops [ outer ].parent = made;

			if ( block == header )
				continue;

			for ( int32_t before : graph.predecessors [ outer < 0 ? block : out.loops [ outer ].header ] )
				work.push ( before );

		}

	}

	for ( int32_t i = out.loops.count ( ) - 1; i >= 0; i-- )
		if ( out.loops [ i ].parent >= 0 )
			out.loops [ i ].depth = out.loops [ out.loops [ i ].parent ].depth + 1;

}

int32_t code::graph_depth ( const flow_loops& loops, int32_t block ) {

	return loops.of [ block ] < 0 ? 0 : loops.loops [ loops.of [ block ] ].depth;

}

bool code::graph_holds ( const flow_loops& loops, int32_t loop, int32_t block ) {

	int32_t walk = loops.of [ block ];

	while ( walk >= 0 && walk != loop )
		walk = loops.loops [ walk ].parent;

	return walk >= 0;

}