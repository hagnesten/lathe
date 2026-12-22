#pragma once

#include "code/compile/middle/ir/ir.h"

namespace code {

	struct ssa_graph {

		stock::list < stock::list < int32_t > > predecessors;
		stock::list < int32_t > order;
		stock::list < int32_t > number;
		stock::list < int32_t > dominator;
		stock::list < stock::list < int32_t > > frontier;
		stock::list < stock::list < int32_t > > children;

	};

	void ssa_prune ( ir_function& into );

	void ssa_build_graph ( const ir_function& from, ssa_graph& out );

	int32_t ssa_intersect ( const ssa_graph& graph, int32_t a, int32_t b );

	bool ssa_dominates ( const ssa_graph& graph, int32_t a, int32_t b );

	void ssa_uses ( const ir_function& from, stock::list < int32_t >& counts );

	void ssa_operands ( ir_function& into, int32_t value, int32_t*& slots, int32_t& count, stock::list < int32_t* >& out );

	void ssa_forward ( ir_function& into, stock::list < int32_t >& forward );

	int32_t ssa_resolve ( stock::list < int32_t >& forward, int32_t value );

	void ssa_copies ( ir_function& into );

	void ssa_promote ( ir_function& into );

	bool ssa_promotable ( const ir_function& from, int32_t slot, const stock::list < uint8_t >& escapes, ir_type& type );

	void ssa_escapes ( const ir_function& from, stock::list < uint8_t >& escapes );

	void ssa_rename ( ir_function& into, const ssa_graph& graph, int32_t block, const stock::list < int32_t >& slot_index, stock::list < stock::list < int32_t > >& stacks, const stock::list < ir_type >& types, stock::list < int32_t >& phi_slot, stock::list < int32_t >& forward, stock::list < uint8_t >& removed );

	void ssa_remove_marked ( ir_function& into, const stock::list < uint8_t >& removed );

	bool ssa_check ( const ir_function& from, stock::writer& why );

}