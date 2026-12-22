#include "code/compile/back/allocate/allocate.h"

void code::allocate_add_read ( allocate_access& out, int32_t reg ) {

	if ( reg >= 0 && out.read_count < ALLOCATE_MOST_OPERANDS )
		out.reads [ out.read_count++ ] = reg;

}

void code::allocate_add_write ( allocate_access& out, int32_t reg ) {

	if ( reg >= 0 && out.write_count < ALLOCATE_MOST_OPERANDS )
		out.writes [ out.write_count++ ] = reg;

}

void code::allocate_access_of ( const machine_instruction& one, allocate_access& out ) {

	out.read_count = 0;
	out.write_count = 0;

	auto address = [ & ] ( const machine_operand& operand ) {

		if ( operand.kind != machine_kind::MEMORY )
			return;

		allocate_add_read ( out, operand.reg );
		allocate_add_read ( out, operand.index );

	};

	auto source = [ & ] ( const machine_operand& operand ) {

		if ( operand.kind == machine_kind::REGISTER )
			allocate_add_read ( out, operand.reg );
		else
			address ( operand );

	};

	auto target = [ & ] ( const machine_operand& operand, bool also_read ) {

		if ( operand.kind == machine_kind::REGISTER ) {

			if ( also_read )
				allocate_add_read ( out, operand.reg );

			allocate_add_write ( out, operand.reg );

		} else {

			address ( operand );

		}

	};

	bool same = one.a.kind == machine_kind::REGISTER && one.b.kind == machine_kind::REGISTER && one.a.reg == one.b.reg;

	switch ( one.op ) {

		case machine_op::MOV:
		case machine_op::MOVZX:
		case machine_op::MOVSX:
		case machine_op::LEA:
		case machine_op::COPY:
		case machine_op::MOVSS:
		case machine_op::MOVSD:
		case machine_op::MOVAPS:
		case machine_op::CVTSI2SS:
		case machine_op::CVTSI2SD:
		case machine_op::CVTTSS2SI:
		case machine_op::CVTTSD2SI:
		case machine_op::CVTSS2SD:
		case machine_op::CVTSD2SS:
		case machine_op::SQRTSS:
		case machine_op::SQRTSD:
		case machine_op::MOVD:
		case machine_op::IMUL3:
		case machine_op::SETCC:
		case machine_op::BSR:
		case machine_op::BSF:

			source ( one.b );
			target ( one.a, false );

			break;

		case machine_op::XOR:
		case machine_op::XORPS:

			if ( same ) {

				allocate_add_write ( out, one.a.reg );

				break;

			}

			source ( one.b );
			target ( one.a, true );

			break;

		case machine_op::ADD:
		case machine_op::SUB:
		case machine_op::AND:
		case machine_op::OR:
		case machine_op::IMUL:
		case machine_op::SHL:
		case machine_op::SHR:
		case machine_op::SAR:
		case machine_op::CMOV:
		case machine_op::ADDSS:
		case machine_op::SUBSS:
		case machine_op::MULSS:
		case machine_op::DIVSS:
		case machine_op::ADDSD:
		case machine_op::SUBSD:
		case machine_op::MULSD:
		case machine_op::DIVSD:
		case machine_op::ANDPS:

			source ( one.b );
			target ( one.a, true );

			break;

		case machine_op::CMP:
		case machine_op::TEST:
		case machine_op::UCOMISS:
		case machine_op::UCOMISD:
		case machine_op::CMPXCHG:

			source ( one.a );
			source ( one.b );

			break;

		case machine_op::XADD:
		case machine_op::XCHG:

			source ( one.b );
			target ( one.a, true );

			break;

		case machine_op::GS_LOAD:

			target ( one.a, false );

			break;

		case machine_op::ADD_SECREL:

			target ( one.a, true );

			break;

		case machine_op::NEG:
		case machine_op::NOT:
		case machine_op::BSWAP:

			target ( one.a, true );

			break;

		case machine_op::EXTEND_AX:

			allocate_add_write ( out, one.a.reg );

			break;

		case machine_op::IDIV:
		case machine_op::DIV:
		case machine_op::MUL_WIDE:
		case machine_op::IMUL_WIDE:
		case machine_op::CALL:

			source ( one.a );

			break;

		default:

			break;

	}

	for ( int32_t r = 0; r < MACHINE_FIRST_VIRTUAL; r++ ) {

		if ( one.reads & ( 1u << r ) )
			allocate_add_read ( out, r );

		if ( one.clobbers & ( 1u << r ) )
			allocate_add_write ( out, r );

	}

}

void code::allocate_successors ( const machine_function& from, int32_t block, stock::list < int32_t >& out ) {

	out.clear ( );

	const machine_block& one = from.blocks [ block ];

	for ( const machine_instruction& instruction : one.code ) {

		if ( ( instruction.op == machine_op::JCC || instruction.op == machine_op::JMP ) && !out.has ( instruction.target ) )
			out.push ( instruction.target );

		if ( instruction.op == machine_op::CALL && instruction.unwind >= 0 && !out.has ( instruction.unwind ) )
			out.push ( instruction.unwind );

	}

	if ( one.code.empty ( ) )
		return;

	machine_op last = one.code.back ( ).op;

	if ( last != machine_op::JMP && last != machine_op::RET && last != machine_op::UD2 && block + 1 < from.blocks.count ( ) && !out.has ( block + 1 ) )
		out.push ( block + 1 );

}

void code::allocate_liveness ( allocate_state& s ) {

	machine_function& f = *s.into;
	int32_t blocks = f.blocks.count ( );
	int32_t words = ( f.classes.count ( ) + 63 ) / 64;
	stock::list < uint64_t > used;
	stock::list < uint64_t > defined;
	allocate_access access;

	s.words = words;
	s.live_in.fill ( blocks * words, 0 );
	s.live_out.fill ( blocks * words, 0 );
	used.fill ( blocks * words, 0 );
	defined.fill ( blocks * words, 0 );

	for ( int32_t b = 0; b < blocks; b++ ) {

		for ( const machine_instruction& one : f.blocks [ b ].code ) {

			allocate_access_of ( one, access );

			for ( int32_t i = 0; i < access.read_count; i++ ) {

				int32_t reg = access.reads [ i ];

				if ( !machine_is_virtual ( reg ) )
					continue;

				int32_t v = reg - MACHINE_FIRST_VIRTUAL;

				if ( ( defined [ b * words + v / 64 ] & ( 1ull << ( v % 64 ) ) ) == 0 )
					used [ b * words + v / 64 ] |= 1ull << ( v % 64 );

			}

			for ( int32_t i = 0; i < access.write_count; i++ ) {

				int32_t reg = access.writes [ i ];

				if ( !machine_is_virtual ( reg ) )
					continue;

				int32_t v = reg - MACHINE_FIRST_VIRTUAL;

				defined [ b * words + v / 64 ] |= 1ull << ( v % 64 );

			}

		}

	}

	stock::list < stock::list < int32_t > > successors;

	successors.resize ( blocks );

	for ( int32_t b = 0; b < blocks; b++ )
		allocate_successors ( f, b, successors [ b ] );

	bool changed = true;

	while ( changed ) {

		changed = false;

		for ( int32_t b = blocks - 1; b >= 0; b-- ) {

			for ( int32_t w = 0; w < words; w++ ) {

				uint64_t out = 0;

				for ( int32_t next : successors [ b ] )
					out |= s.live_in [ next * words + w ];

				uint64_t in = used [ b * words + w ] | ( out & ~defined [ b * words + w ] );

				if ( out != s.live_out [ b * words + w ] || in != s.live_in [ b * words + w ] ) {

					s.live_out [ b * words + w ] = out;
					s.live_in [ b * words + w ] = in;
					changed = true;

				}

			}

		}

	}

}

void code::allocate_intervals ( allocate_state& s ) {

	machine_function& f = *s.into;
	int32_t position = 0;
	allocate_access access;

	s.intervals.clear ( );
	s.intervals.resize ( f.classes.count ( ) );
	s.block_start.fill ( f.blocks.count ( ), 0 );
	s.block_end.fill ( f.blocks.count ( ), 0 );

	for ( int32_t v = 0; v < f.classes.count ( ); v++ ) {

		s.intervals [ v ].vreg = v + MACHINE_FIRST_VIRTUAL;
		s.intervals [ v ].is_float = f.classes [ v ] != 0;

	}

	for ( int32_t b = 0; b < f.blocks.count ( ); b++ ) {

		s.block_start [ b ] = position * 2;

		for ( const machine_instruction& one : f.blocks [ b ].code ) {

			allocate_access_of ( one, access );

			for ( int32_t i = 0; i < access.read_count; i++ ) {

				if ( !machine_is_virtual ( access.reads [ i ] ) )
					continue;

				allocate_interval& made = s.intervals [ access.reads [ i ] - MACHINE_FIRST_VIRTUAL ];

				if ( position * 2 < made.start )
					made.start = position * 2;

				if ( position * 2 > made.end )
					made.end = position * 2;

			}

			for ( int32_t i = 0; i < access.write_count; i++ ) {

				if ( !machine_is_virtual ( access.writes [ i ] ) )
					continue;

				allocate_interval& made = s.intervals [ access.writes [ i ] - MACHINE_FIRST_VIRTUAL ];

				if ( position * 2 + 1 < made.start )
					made.start = position * 2 + 1;

				if ( position * 2 + 1 > made.end )
					made.end = position * 2 + 1;

			}

			position++;

		}

		s.block_end [ b ] = position * 2 - 1;

	}

	for ( int32_t b = 0; b < f.blocks.count ( ); b++ ) {

		if ( f.blocks [ b ].code.empty ( ) )
			continue;

		for ( int32_t v = 0; v < f.classes.count ( ); v++ ) {

			uint64_t bit = 1ull << ( v % 64 );
			allocate_interval& made = s.intervals [ v ];

			if ( s.live_in [ b * s.words + v / 64 ] & bit ) {

				if ( s.block_start [ b ] < made.start )
					made.start = s.block_start [ b ];

				if ( s.block_start [ b ] > made.end )
					made.end = s.block_start [ b ];

			}

			if ( s.live_out [ b * s.words + v / 64 ] & bit ) {

				if ( s.block_end [ b ] > made.end )
					made.end = s.block_end [ b ];

				if ( s.block_end [ b ] < made.start )
					made.start = s.block_end [ b ];

			}

		}

	}

}

void code::allocate_fixed ( allocate_state& s ) {

	machine_function& f = *s.into;
	int32_t position = 0;
	int32_t open [ MACHINE_FIRST_VIRTUAL ];
	int32_t last [ MACHINE_FIRST_VIRTUAL ];
	allocate_access access;

	s.fixed.clear ( );
	s.fixed.resize ( MACHINE_FIRST_VIRTUAL );

	for ( int32_t b = 0; b < f.blocks.count ( ); b++ ) {

		for ( int32_t r = 0; r < MACHINE_FIRST_VIRTUAL; r++ ) {

			open [ r ] = -1;
			last [ r ] = -1;

		}

		for ( const machine_instruction& one : f.blocks [ b ].code ) {

			allocate_access_of ( one, access );

			for ( int32_t i = 0; i < access.read_count; i++ ) {

				int32_t reg = access.reads [ i ];

				if ( machine_is_virtual ( reg ) )
					continue;

				if ( open [ reg ] < 0 )
					open [ reg ] = s.block_start [ b ];

				last [ reg ] = position * 2;

			}

			for ( int32_t i = 0; i < access.write_count; i++ ) {

				int32_t reg = access.writes [ i ];

				if ( machine_is_virtual ( reg ) )
					continue;

				if ( MACHINE_SAVED_MASK & ( 1u << reg ) )
					f.saved |= 1u << reg;

				if ( open [ reg ] >= 0 ) {

					allocate_segment& made = s.fixed [ reg ].emplace ( );

					made.start = open [ reg ];
					made.end = last [ reg ] > open [ reg ] ? last [ reg ] : open [ reg ];

				}

				open [ reg ] = position * 2 + 1;
				last [ reg ] = position * 2 + 1;

			}

			position++;

		}

		for ( int32_t r = 0; r < MACHINE_FIRST_VIRTUAL; r++ ) {

			if ( open [ r ] < 0 )
				continue;

			allocate_segment& made = s.fixed [ r ].emplace ( );

			made.start = open [ r ];
			made.end = last [ r ] > open [ r ] ? last [ r ] : open [ r ];

		}

	}

}

bool code::allocate_conflicts ( const allocate_state& s, int32_t reg, int32_t start, int32_t end ) {

	for ( const allocate_segment& one : s.fixed [ reg ] )
		if ( one.start <= end && one.end >= start )
			return true;

	return false;

}

bool code::allocate_scan ( allocate_state& s, stock::writer& why ) {

	machine_function& f = *s.into;
	const int32_t integers [ 13 ] = { MACHINE_RAX, MACHINE_RCX, MACHINE_RDX, MACHINE_R8, MACHINE_R9, MACHINE_RBX, MACHINE_RSI, MACHINE_RDI, MACHINE_RBP, MACHINE_R12, MACHINE_R13, MACHINE_R14, MACHINE_R15 };
	const int32_t floats [ 14 ] = { MACHINE_XMM0, MACHINE_XMM0 + 1, MACHINE_XMM0 + 2, MACHINE_XMM0 + 3, MACHINE_XMM6, MACHINE_XMM6 + 1, MACHINE_XMM6 + 2, MACHINE_XMM6 + 3, MACHINE_XMM6 + 4, MACHINE_XMM6 + 5, MACHINE_XMM6 + 6, MACHINE_XMM6 + 7, MACHINE_XMM6 + 8, MACHINE_XMM6 + 9 };
	stock::list < int32_t > order;
	stock::list < int32_t > active;
	int32_t holder [ MACHINE_FIRST_VIRTUAL ];

	for ( int32_t r = 0; r < MACHINE_FIRST_VIRTUAL; r++ )
		holder [ r ] = -1;

	for ( int32_t i = 0; i < s.intervals.count ( ); i++ )
		if ( s.intervals [ i ].end >= 0 )
			order.push ( i );

	for ( int32_t i = 1; i < order.count ( ); i++ )
		for ( int32_t j = i; j > 0 && s.intervals [ order [ j ] ].start < s.intervals [ order [ j - 1 ] ].start; j-- ) {

			int32_t swap = order [ j ];

			order [ j ] = order [ j - 1 ];
			order [ j - 1 ] = swap;

		}

	for ( int32_t index : order ) {

		allocate_interval& one = s.intervals [ index ];
		int32_t kept = 0;

		for ( int32_t i = 0; i < active.count ( ); i++ ) {

			allocate_interval& other = s.intervals [ active [ i ] ];

			if ( other.end < one.start ) {

				if ( other.reg >= 0 && holder [ other.reg ] == active [ i ] )
					holder [ other.reg ] = -1;

				continue;

			}

			active [ kept++ ] = active [ i ];

		}

		active.cut ( kept );

		const int32_t* pool = one.is_float ? floats : integers;
		int32_t pool_size = one.is_float ? 14 : 13;
		int32_t chosen = -1;
		int32_t hint = f.hints [ index ];

		if ( hint >= 0 ) {

			int32_t wanted = machine_is_virtual ( hint ) ? s.intervals [ hint - MACHINE_FIRST_VIRTUAL ].reg : hint;

			if ( wanted >= 0 && holder [ wanted ] < 0 && machine_is_float_register ( wanted ) == one.is_float && !allocate_conflicts ( s, wanted, one.start, one.end ) ) {

				bool allowed = false;

				for ( int32_t i = 0; i < pool_size; i++ )
					allowed = allowed || pool [ i ] == wanted;

				if ( allowed )
					chosen = wanted;

			}

		}

		for ( int32_t i = 0; i < pool_size && chosen < 0; i++ )
			if ( holder [ pool [ i ] ] < 0 && !allocate_conflicts ( s, pool [ i ], one.start, one.end ) )
				chosen = pool [ i ];

		if ( chosen < 0 ) {

			int32_t victim = -1;

			for ( int32_t i = 0; i < active.count ( ); i++ ) {

				allocate_interval& other = s.intervals [ active [ i ] ];

				if ( other.reg < 0 || other.is_float != one.is_float || other.end <= one.end || allocate_conflicts ( s, other.reg, one.start, one.end ) )
					continue;

				if ( victim < 0 || other.end > s.intervals [ victim ].end )
					victim = active [ i ];

			}

			if ( victim >= 0 ) {

				chosen = s.intervals [ victim ].reg;
				s.intervals [ victim ].reg = -1;
				s.intervals [ victim ].spill = f.slots.count ( );
				f.slots.emplace ( ).size = 8;
				f.slots.back ( ).align = 8;
				f.spills++;

			}

		}

		if ( chosen < 0 ) {

			one.spill = f.slots.count ( );
			f.slots.emplace ( ).size = 8;
			f.slots.back ( ).align = 8;
			f.spills++;

			continue;

		}

		one.reg = chosen;
		holder [ chosen ] = index;
		active.push ( index );

		if ( MACHINE_SAVED_MASK & ( 1u << chosen ) )
			f.saved |= 1u << chosen;

	}

	return true;

}

bool code::allocate_map ( allocate_state& s, machine_operand& operand, bool read, bool write, int32_t& next_integer, int32_t& next_float, stock::list < machine_instruction >& before, stock::list < machine_instruction >& after, stock::writer& why ) {

	auto place = [ & ] ( int32_t& reg, bool reading, bool writing, uint8_t size ) {

		if ( !machine_is_virtual ( reg ) )
			return true;

		const allocate_interval& one = s.intervals [ reg - MACHINE_FIRST_VIRTUAL ];

		if ( one.reg >= 0 ) {

			reg = one.reg;

			return true;

		}

		if ( one.spill < 0 ) {

			why.add ( "a register was never given a place" );

			return false;

		}

		int32_t scratch = -1;

		if ( one.is_float )
			scratch = next_float == 0 ? MACHINE_FLOAT_SCRATCH_A : next_float == 1 ? MACHINE_FLOAT_SCRATCH_B : -1;
		else
			scratch = next_integer == 0 ? MACHINE_SCRATCH_A : next_integer == 1 ? MACHINE_SCRATCH_B : -1;

		if ( one.is_float )
			next_float++;
		else
			next_integer++;

		if ( scratch < 0 ) {

			why.add ( "an instruction needs more spilled registers than there are scratch registers" );

			return false;

		}

		machine_instruction move;

		move.op = one.is_float ? machine_op::MOVSD : machine_op::MOV;
		move.size = 8;

		if ( reading ) {

			move.a = machine_register ( scratch, 8 );
			move.b = machine_slot_memory ( one.spill, 0, 8 );
			before.push ( move );

		}

		if ( writing ) {

			move.a = machine_slot_memory ( one.spill, 0, 8 );
			move.b = machine_register ( scratch, 8 );
			after.push ( move );

		}

		reg = scratch;

		return true;

	};

	if ( operand.kind == machine_kind::REGISTER )
		return place ( operand.reg, read, write, operand.size );

	if ( operand.kind == machine_kind::MEMORY ) {

		if ( operand.reg >= 0 && !place ( operand.reg, true, false, 8 ) )
			return false;

		int32_t held = next_integer;

		if ( operand.index >= 0 && !place ( operand.index, true, false, 8 ) )
			return false;

		if ( held > 0 && next_integer > held ) {

			machine_instruction sum;

			sum.op = machine_op::LEA;
			sum.size = 8;
			sum.a = machine_register ( operand.reg, 8 );
			sum.b = operand;
			before.push ( sum );
			operand = machine_memory ( operand.reg, 0, operand.size );
			next_integer = held;

		}
	}

	return true;

}

bool code::allocate_rewrite ( allocate_state& s, stock::writer& why ) {

	machine_function& f = *s.into;

	for ( machine_block& block : f.blocks ) {

		stock::list < machine_instruction > rewritten;

		for ( const machine_instruction& given : block.code ) {

			machine_instruction one = given;
			stock::list < machine_instruction > before;
			stock::list < machine_instruction > after;
			int32_t next_integer = 0;
			int32_t next_float = 0;
			allocate_access access;

			allocate_access_of ( given, access );

			bool a_read = false;
			bool a_write = false;
			bool b_read = false;

			if ( given.a.kind == machine_kind::REGISTER ) {

				for ( int32_t i = 0; i < access.read_count; i++ )
					a_read = a_read || access.reads [ i ] == given.a.reg;

				for ( int32_t i = 0; i < access.write_count; i++ )
					a_write = a_write || access.writes [ i ] == given.a.reg;

			}

			if ( given.b.kind == machine_kind::REGISTER )
				for ( int32_t i = 0; i < access.read_count; i++ )
					b_read = b_read || access.reads [ i ] == given.b.reg;

			bool same = given.a.kind == machine_kind::REGISTER && given.b.kind == machine_kind::REGISTER && given.a.reg == given.b.reg && machine_is_virtual ( given.a.reg );

			bool ahead = given.b.kind == machine_kind::MEMORY;

			if ( ahead && !allocate_map ( s, one.b, false, false, next_integer, next_float, before, after, why ) )
				return false;

			if ( !allocate_map ( s, one.a, a_read || same, a_write, next_integer, next_float, before, after, why ) )
				return false;

			if ( same )
				one.b.reg = one.a.reg;
			else if ( !ahead && !allocate_map ( s, one.b, b_read, false, next_integer, next_float, before, after, why ) )
				return false;
			if ( one.op == machine_op::COPY && one.a.kind == machine_kind::REGISTER && one.b.kind == machine_kind::REGISTER && one.a.reg == one.b.reg && before.empty ( ) && after.empty ( ) )
				continue;

			for ( const machine_instruction& extra : before )
				rewritten.push ( extra );

			rewritten.push ( one );

			for ( const machine_instruction& extra : after )
				rewritten.push ( extra );

		}

		block.code = stock::move ( rewritten );

	}

	return true;

}

bool code::allocate_function ( machine_function& into, stock::writer& why ) {

	allocate_state s;

	s.into = &into;
	allocate_liveness ( s );
	allocate_intervals ( s );
	allocate_fixed ( s );

	if ( !allocate_scan ( s, why ) )
		return false;

	return allocate_rewrite ( s, why );

}