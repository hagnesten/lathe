#include "code/compile/middle/ssa/ssa.h"

void code::ssa_prune ( ir_function& into ) {

	stock::list < uint8_t > seen;
	stock::list < int32_t > work;

	seen.fill ( into.blocks.count ( ), 0 );

	if ( into.blocks.empty ( ) )
		return;

	work.push ( into.entry );
	seen [ into.entry ] = 1;

	while ( !work.empty ( ) ) {

		int32_t block = work.back ( );
		int32_t next [ 2 ];
		int32_t count = 0;

		work.pop ( );
		ir_successors ( into, block, next, count );

		for ( int32_t i = 0; i < count; i++ ) {

			if ( seen [ next [ i ] ] )
				continue;

			seen [ next [ i ] ] = 1;
			work.push ( next [ i ] );

		}

	}

	for ( int32_t b = 0; b < into.blocks.count ( ); b++ ) {

		if ( seen [ b ] || !into.blocks [ b ].alive )
			continue;

		into.blocks [ b ].alive = false;

		for ( int32_t at : into.blocks [ b ].code )
			into.values [ at ].op = ir_op::NOP;

		into.blocks [ b ].code.clear ( );

	}

	for ( int32_t b = 0; b < into.blocks.count ( ); b++ ) {

		if ( !into.blocks [ b ].alive )
			continue;

		for ( int32_t at : into.blocks [ b ].code ) {

			ir_instruction& one = into.values [ at ];

			if ( one.op != ir_op::PHI )
				continue;

			int32_t kept = 0;

			for ( int32_t i = 0; i < one.count; i++ ) {

				int32_t from = into.operands [ one.first + i * 2 ];

				if ( !into.blocks [ from ].alive )
					continue;

				into.operands [ one.first + kept * 2 ] = from;
				into.operands [ one.first + kept * 2 + 1 ] = into.operands [ one.first + i * 2 + 1 ];
				kept++;

			}

			one.count = kept;

		}

	}

}

void code::ssa_build_graph ( const ir_function& from, ssa_graph& out ) {

	int32_t count = from.blocks.count ( );

	ir_predecessors ( from, out.predecessors );
	out.order.clear ( );
	out.number.fill ( count, -1 );
	out.dominator.fill ( count, -1 );
	out.frontier.clear ( );
	out.frontier.resize ( count );
	out.children.clear ( );
	out.children.resize ( count );

	if ( count == 0 )
		return;

	stock::list < int32_t > stack;
	stock::list < int32_t > cursor;
	stock::list < int32_t > post;
	stock::list < uint8_t > seen;

	seen.fill ( count, 0 );
	cursor.fill ( count, 0 );
	stack.push ( from.entry );
	seen [ from.entry ] = 1;

	while ( !stack.empty ( ) ) {

		int32_t block = stack.back ( );
		int32_t next [ 2 ];
		int32_t amount = 0;

		ir_successors ( from, block, next, amount );

		if ( cursor [ block ] < amount ) {

			int32_t child = next [ cursor [ block ]++ ];

			if ( !seen [ child ] ) {

				seen [ child ] = 1;
				stack.push ( child );

			}

			continue;

		}

		post.push ( block );
		stack.pop ( );

	}

	for ( int32_t i = post.count ( ) - 1; i >= 0; i-- ) {

		out.number [ post [ i ] ] = out.order.count ( );
		out.order.push ( post [ i ] );

	}

	out.dominator [ from.entry ] = from.entry;

	bool changed = true;

	while ( changed ) {

		changed = false;

		for ( int32_t i = 1; i < out.order.count ( ); i++ ) {

			int32_t block = out.order [ i ];
			int32_t chosen = -1;

			for ( int32_t before : out.predecessors [ block ] ) {

				if ( out.number [ before ] < 0 || out.dominator [ before ] < 0 )
					continue;

				chosen = chosen < 0 ? before : ssa_intersect ( out, before, chosen );

			}

			if ( chosen >= 0 && out.dominator [ block ] != chosen ) {

				out.dominator [ block ] = chosen;
				changed = true;

			}

		}

	}

	for ( int32_t block : out.order ) {

		if ( block != from.entry && out.dominator [ block ] >= 0 )
			out.children [ out.dominator [ block ] ].push ( block );

		if ( out.predecessors [ block ].count ( ) < 2 )
			continue;

		for ( int32_t before : out.predecessors [ block ] ) {

			if ( out.number [ before ] < 0 )
				continue;

			int32_t runner = before;

			while ( runner >= 0 && runner != out.dominator [ block ] ) {

				if ( !out.frontier [ runner ].has ( block ) )
					out.frontier [ runner ].push ( block );

				if ( runner == out.dominator [ runner ] )
					break;

				runner = out.dominator [ runner ];

			}

		}

	}

}

int32_t code::ssa_intersect ( const ssa_graph& graph, int32_t a, int32_t b ) {

	while ( a != b ) {

		while ( graph.number [ a ] > graph.number [ b ] )
			a = graph.dominator [ a ];

		while ( graph.number [ b ] > graph.number [ a ] )
			b = graph.dominator [ b ];

	}

	return a;

}

bool code::ssa_dominates ( const ssa_graph& graph, int32_t a, int32_t b ) {

	for ( int32_t walk = b; walk >= 0; walk = graph.dominator [ walk ] ) {

		if ( walk == a )
			return true;

		if ( graph.dominator [ walk ] == walk )
			return false;

	}

	return false;

}

void code::ssa_operands ( ir_function& into, int32_t value, int32_t*& slots, int32_t& count, stock::list < int32_t* >& out ) {

	ir_instruction& one = into.values [ value ];

	out.clear ( );

	if ( one.a >= 0 )
		out.push ( &one.a );

	if ( one.b >= 0 )
		out.push ( &one.b );

	if ( one.c >= 0 )
		out.push ( &one.c );

	if ( ir_takes_list ( one.op ) ) {

		for ( int32_t i = 0; i < one.count; i++ )
			out.push ( &into.operands [ one.first + i ] );

	} else if ( one.op == ir_op::PHI ) {

		for ( int32_t i = 0; i < one.count; i++ )
			out.push ( &into.operands [ one.first + i * 2 + 1 ] );

	}

	slots = nullptr;
	count = out.count ( );

}

void code::ssa_uses ( const ir_function& from, stock::list < int32_t >& counts ) {

	counts.fill ( from.values.count ( ), 0 );

	for ( const ir_block& block : from.blocks ) {

		if ( !block.alive )
			continue;

		for ( int32_t at : block.code ) {

			const ir_instruction& one = from.values [ at ];

			if ( one.a >= 0 )
				counts [ one.a ]++;

			if ( one.b >= 0 )
				counts [ one.b ]++;

			if ( one.c >= 0 )
				counts [ one.c ]++;

			if ( ir_takes_list ( one.op ) )
				for ( int32_t i = 0; i < one.count; i++ )
					counts [ from.operands [ one.first + i ] ]++;
			else if ( one.op == ir_op::PHI )
				for ( int32_t i = 0; i < one.count; i++ )
					counts [ from.operands [ one.first + i * 2 + 1 ] ]++;

		}

	}

}

int32_t code::ssa_resolve ( stock::list < int32_t >& forward, int32_t value ) {

	int32_t walk = value;
	int32_t guard = 0;

	while ( walk >= 0 && walk < forward.count ( ) && forward [ walk ] >= 0 && guard++ < forward.count ( ) )
		walk = forward [ walk ];

	int32_t fix = value;

	while ( fix >= 0 && fix < forward.count ( ) && forward [ fix ] >= 0 && fix != walk ) {

		int32_t next = forward [ fix ];

		forward [ fix ] = walk;
		fix = next;

	}

	return walk;

}

void code::ssa_forward ( ir_function& into, stock::list < int32_t >& forward ) {

	stock::list < int32_t* > places;
	int32_t* slots = nullptr;
	int32_t count = 0;

	for ( ir_block& block : into.blocks ) {

		if ( !block.alive )
			continue;

		for ( int32_t at : block.code ) {

			ssa_operands ( into, at, slots, count, places );

			for ( int32_t* place : places )
				*place = ssa_resolve ( forward, *place );

		}

	}

}

void code::ssa_escapes ( const ir_function& from, stock::list < uint8_t >& escapes ) {

	escapes.fill ( from.values.count ( ), 0 );

	for ( const ir_block& block : from.blocks ) {

		if ( !block.alive )
			continue;

		for ( int32_t at : block.code ) {

			const ir_instruction& one = from.values [ at ];

			auto mark = [ & ] ( int32_t value ) {

				if ( value >= 0 && from.values [ value ].op == ir_op::SLOT )
					escapes [ value ] = 1;

			};

			if ( one.op == ir_op::LOAD ) {

				mark ( one.b );

			} else if ( one.op == ir_op::STORE ) {

				mark ( one.b );

			} else {

				mark ( one.a );
				mark ( one.b );
				mark ( one.c );

				if ( ir_takes_list ( one.op ) )
					for ( int32_t i = 0; i < one.count; i++ )
						mark ( from.operands [ one.first + i ] );
				else if ( one.op == ir_op::PHI )
					for ( int32_t i = 0; i < one.count; i++ )
						mark ( from.operands [ one.first + i * 2 + 1 ] );

			}

		}

	}

}

bool code::ssa_promotable ( const ir_function& from, int32_t slot, const stock::list < uint8_t >& escapes, ir_type& type ) {

	if ( escapes [ slot ] )
		return false;

	type = ir_type::NONE;

	return true;

}

void code::ssa_rename ( ir_function& into, const ssa_graph& graph, int32_t root, const stock::list < int32_t >& slot_index, stock::list < stock::list < int32_t > >& stacks, const stock::list < ir_type >& types, stock::list < int32_t >& phi_slot, stock::list < int32_t >& forward, stock::list < uint8_t >& removed ) {

	stock::list < int32_t > frames;
	stock::list < int32_t > log;
	stock::list < int32_t > log_marks;
	stock::list < int32_t > undefined;

	undefined.fill ( stacks.count ( ), -1 );
	frames.push ( root );
	frames.push ( 0 );

	auto top = [ & ] ( int32_t slot ) {

		if ( !stacks [ slot ].empty ( ) )
			return stacks [ slot ].back ( );

		if ( undefined [ slot ] < 0 ) {

			ir_instruction made;

			made.op = ir_op::CONSTANT;
			made.type = types [ slot ];
			into.values.push ( made );
			undefined [ slot ] = into.values.count ( ) - 1;

		}

		return undefined [ slot ];

	};

	while ( !frames.empty ( ) ) {

		int32_t state = frames.back ( );
		int32_t block = frames [ frames.count ( ) - 2 ];

		if ( state == 1 ) {

			frames.pop ( );
			frames.pop ( );

			int32_t mark = log_marks.back ( );

			log_marks.pop ( );

			while ( log.count ( ) > mark ) {

				stacks [ log.back ( ) ].pop ( );
				log.pop ( );

			}

			continue;

		}

		frames.back ( ) = 1;
		log_marks.push ( log.count ( ) );

		for ( int32_t at : into.blocks [ block ].code ) {

			ir_instruction& one = into.values [ at ];

			if ( one.op == ir_op::PHI && at < phi_slot.count ( ) && phi_slot [ at ] >= 0 ) {

				stacks [ phi_slot [ at ] ].push ( at );
				log.push ( phi_slot [ at ] );

				continue;

			}

			if ( one.op == ir_op::LOAD && one.a >= 0 && slot_index [ one.a ] >= 0 ) {

				forward [ at ] = top ( slot_index [ one.a ] );
				removed [ at ] = 1;

				continue;

			}

			if ( one.op == ir_op::STORE && one.a >= 0 && slot_index [ one.a ] >= 0 ) {

				stacks [ slot_index [ one.a ] ].push ( one.b );
				log.push ( slot_index [ one.a ] );
				removed [ at ] = 1;

			}

		}

		int32_t next [ 2 ];
		int32_t count = 0;

		ir_successors ( into, block, next, count );

		for ( int32_t i = 0; i < count; i++ ) {

			for ( int32_t at : into.blocks [ next [ i ] ].code ) {

				if ( into.values [ at ].op != ir_op::PHI )
					break;

				if ( at >= phi_slot.count ( ) || phi_slot [ at ] < 0 )
					continue;

				ir_phi_add ( into, at, block, top ( phi_slot [ at ] ) );

			}

		}

		for ( int32_t i = graph.children [ block ].count ( ) - 1; i >= 0; i-- ) {

			frames.push ( graph.children [ block ] [ i ] );
			frames.push ( 0 );

		}

	}

}

void code::ssa_remove_marked ( ir_function& into, const stock::list < uint8_t >& removed ) {

	for ( ir_block& block : into.blocks ) {

		int32_t kept = 0;

		for ( int32_t i = 0; i < block.code.count ( ); i++ ) {

			int32_t at = block.code [ i ];

			if ( at < removed.count ( ) && removed [ at ] ) {

				into.values [ at ].op = ir_op::NOP;

				continue;

			}

			block.code [ kept++ ] = at;

		}

		block.code.cut ( kept );

	}

}

void code::ssa_copies ( ir_function& into ) {

	stock::list < int32_t > forward;
	stock::list < uint8_t > removed;

	forward.fill ( into.values.count ( ), -1 );
	removed.fill ( into.values.count ( ), 0 );

	for ( int32_t v = 0; v < into.values.count ( ); v++ ) {

		if ( into.values [ v ].op != ir_op::COPY )
			continue;

		forward [ v ] = into.values [ v ].a;
		removed [ v ] = 1;

	}

	ssa_forward ( into, forward );

	for ( int32_t v = 0; v < into.values.count ( ); v++ )
		if ( into.values [ v ].op == ir_op::COPY_MEMORY && into.values [ v ].a == into.values [ v ].b )
			removed [ v ] = 1;

	ssa_remove_marked ( into, removed );

}

void code::ssa_promote ( ir_function& into ) {

	ssa_prune ( into );
	ssa_copies ( into );

	stock::list < uint8_t > escapes;
	stock::list < int32_t > slot_index;
	stock::list < ir_type > types;
	stock::list < uint8_t > mixed;
	stock::list < int64_t > sizes;
	int32_t slots = 0;

	ssa_escapes ( into, escapes );
	slot_index.fill ( into.values.count ( ), -1 );

	for ( int32_t v = 0; v < into.values.count ( ); v++ ) {

		if ( into.values [ v ].op != ir_op::SLOT || escapes [ v ] || ( into.values [ v ].flags & IR_VOLATILE ) )
			continue;

		slot_index [ v ] = slots++;
		types.push ( ir_type::NONE );
		mixed.push ( 0 );
		sizes.push ( into.values [ v ].number );

	}

	if ( slots == 0 )
		return;

	for ( const ir_block& block : into.blocks ) {

		if ( !block.alive )
			continue;

		for ( int32_t at : block.code ) {

			const ir_instruction& one = into.values [ at ];
			int32_t slot = -1;
			ir_type used = ir_type::NONE;

			if ( one.op == ir_op::LOAD && one.a >= 0 && slot_index [ one.a ] >= 0 ) {

				slot = slot_index [ one.a ];
				used = one.type;

			} else if ( one.op == ir_op::STORE && one.a >= 0 && slot_index [ one.a ] >= 0 ) {

				slot = slot_index [ one.a ];
				used = into.values [ one.b ].type;

			}

			if ( slot < 0 )
				continue;

			if ( types [ slot ] == ir_type::NONE )
				types [ slot ] = used;
			else if ( types [ slot ] != used )
				mixed [ slot ] = 1;

		}

	}

	for ( int32_t v = 0; v < into.values.count ( ); v++ ) {

		int32_t slot = slot_index [ v ];

		if ( slot < 0 )
			continue;

		if ( mixed [ slot ] || types [ slot ] == ir_type::NONE || types [ slot ] == ir_type::B || ir_size ( types [ slot ] ) != sizes [ slot ] )
			slot_index [ v ] = -1;

	}

	ssa_graph graph;

	ssa_build_graph ( into, graph );

	stock::list < int32_t > phi_slot;
	stock::list < stock::list < int32_t > > stacks;
	stock::list < int32_t > slot_value;

	slot_value.fill ( slots, -1 );

	for ( int32_t v = 0; v < slot_index.count ( ); v++ )
		if ( slot_index [ v ] >= 0 )
			slot_value [ slot_index [ v ] ] = v;

	stacks.resize ( slots );

	for ( int32_t slot = 0; slot < slots; slot++ ) {

		if ( slot_value [ slot ] < 0 )
			continue;

		stock::list < uint8_t > has_phi;
		stock::list < uint8_t > queued;
		stock::list < int32_t > work;

		has_phi.fill ( into.blocks.count ( ), 0 );
		queued.fill ( into.blocks.count ( ), 0 );

		for ( int32_t b = 0; b < into.blocks.count ( ); b++ ) {

			if ( !into.blocks [ b ].alive )
				continue;

			for ( int32_t at : into.blocks [ b ].code ) {

				const ir_instruction& one = into.values [ at ];

				if ( one.op == ir_op::STORE && one.a == slot_value [ slot ] && !queued [ b ] ) {

					queued [ b ] = 1;
					work.push ( b );

				}

			}

		}

		while ( !work.empty ( ) ) {

			int32_t block = work.back ( );

			work.pop ( );

			for ( int32_t edge : graph.frontier [ block ] ) {

				if ( has_phi [ edge ] )
					continue;

				has_phi [ edge ] = 1;

				ir_instruction made;

				made.op = ir_op::PHI;
				made.type = types [ slot ];
				made.block = edge;
				made.first = into.operands.count ( );
				into.values.push ( made );

				int32_t phi = into.values.count ( ) - 1;

				into.blocks [ edge ].code.insert ( 0, phi );

				while ( phi_slot.count ( ) <= phi )
					phi_slot.push ( -1 );

				phi_slot [ phi ] = slot;

				if ( !queued [ edge ] ) {

					queued [ edge ] = 1;
					work.push ( edge );

				}

			}

		}

	}

	stock::list < int32_t > forward;
	stock::list < uint8_t > removed;
	stock::list < int32_t > index_by_value = slot_index;

	while ( index_by_value.count ( ) < into.values.count ( ) )
		index_by_value.push ( -1 );

	forward.fill ( into.values.count ( ) + slots, -1 );
	removed.fill ( into.values.count ( ) + slots, 0 );
	ssa_rename ( into, graph, into.entry, index_by_value, stacks, types, phi_slot, forward, removed );

	while ( forward.count ( ) < into.values.count ( ) )
		forward.push ( -1 );

	ssa_remove_marked ( into, removed );
	ssa_forward ( into, forward );

}

bool code::ssa_check ( const ir_function& from, stock::writer& why ) {

	for ( int32_t b = 0; b < from.blocks.count ( ); b++ ) {

		const ir_block& block = from.blocks [ b ];

		if ( !block.alive )
			continue;

		if ( block.code.empty ( ) || !ir_is_terminator ( from.values [ block.code.back ( ) ].op ) ) {

			why.add ( "block b" ).number ( b ).add ( " does not end in a jump or return" );

			return false;

		}

		for ( int32_t i = 0; i < block.code.count ( ); i++ ) {

			const ir_instruction& one = from.values [ block.code [ i ] ];

			if ( one.op == ir_op::NOP ) {

				why.add ( "a removed value is still in block b" ).number ( b );

				return false;

			}

			int32_t operands [ 3 ] = { one.a, one.b, one.c };

			for ( int32_t value : operands ) {

				if ( value >= from.values.count ( ) || ( value >= 0 && from.values [ value ].op == ir_op::NOP ) ) {

					why.add ( "v" ).number ( block.code [ i ] ).add ( " uses a value that is gone" );

					return false;

				}

			}

		}

	}

	return true;

}