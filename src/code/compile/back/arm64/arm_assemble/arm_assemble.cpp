#include "code/compile/back/arm64/arm_assemble/arm_assemble.h"

void code::arm_assemble_layout ( machine_function& from, int32_t cookie_symbol, arm_assemble_frame& frame ) {

	uint64_t clobbered = 0;

	for ( const machine_block& block : from.blocks )
		for ( const machine_instruction& one : block.code )
			clobbered |= one.op == machine_op::RAW ? one.clobbers : 0;

	from.saved |= clobbered & ARM_RULES_SAVED;
	frame.coded = from.coded;
	frame.takes_stack = from.takes_stack || ( from.coded && from.based );
	frame.base = frame.takes_stack ? ARM_X29 : ARM_SP;

	if ( from.calls || from.homed || from.takes_stack || from.based || from.saved != 0 || ( clobbered & ( 1ull << ARM_X30 | 1ull << ARM_X29 ) ) != 0 ) {

		frame.kept [ frame.kept_count++ ] = ARM_X29;
		frame.kept [ frame.kept_count++ ] = ARM_X30;

	}

	for ( int32_t reg = ARM_X19; reg <= ARM_X28; reg++ )
		if ( from.saved & ( 1ull << reg ) )
			frame.kept [ frame.kept_count++ ] = reg;

	for ( int32_t reg = ARM_V8; reg <= ARM_V15; reg++ )
		if ( from.saved & ( 1ull << reg ) )
			frame.kept [ frame.kept_count++ ] = reg;

	frame.kept_size = ( frame.kept_count * 8 + 15 ) / 16 * 16 + ( from.homed ? ARM_ASSEMBLE_HOMES : 0 );

	int64_t offset = ( ( from.calls ? from.outgoing : 0 ) + 15 ) / 16 * 16;

	frame.outgoing = offset;

	for ( machine_slot& slot : from.slots ) {

		int32_t align = slot.align > 16 ? 16 : slot.align > 0 ? slot.align : 1;

		offset = ( offset + align - 1 ) / align * align;
		slot.offset = offset;
		offset += slot.size > 0 ? slot.size : 1;

	}

	frame.cookie_symbol = from.guarded ? cookie_symbol : -1;

	if ( frame.cookie_symbol >= 0 ) {

		frame.cookie = static_cast < int32_t > ( ( offset + 7 ) / 8 * 8 );
		offset = frame.cookie + 8;

	}

	frame.size = ( offset + 15 ) / 16 * 16;

}

bool code::arm_assemble_resolve ( machine_operand& operand, const machine_function& from, const arm_assemble_frame& frame ) {

	if ( operand.kind != machine_kind::MEMORY )
		return true;

	if ( operand.slot == MACHINE_ABOVE_OUTGOING ) {

		operand.value += frame.outgoing;
		operand.slot = -1;

	}

	if ( operand.slot >= 0 ) {

		if ( operand.slot >= from.slots.count ( ) )
			return false;

		operand.reg = frame.base;
		operand.value += from.slots [ operand.slot ].offset;
		operand.slot = -1;

	}

	if ( operand.incoming != MACHINE_NOT_INCOMING ) {

		operand.reg = frame.base;
		operand.value += frame.size + ( operand.incoming == IR_RETURN_PLACE ? 8 : frame.kept_size + operand.incoming );
		operand.incoming = MACHINE_NOT_INCOMING;

	}

	return true;

}

void code::arm_assemble_pair ( encode_output& out, uint32_t word, int32_t first, int32_t second, int64_t offset ) {

	if ( first >= ARM_V0 )
		word ^= ARM_ASSEMBLE_LANE_PAIR;

	arm_encode_word ( out, word | ( static_cast < uint32_t > ( offset / 8 ) & 0x7Fu ) << 15 | arm_encode_field ( second ) << 10 | ARM_SP << 5 | arm_encode_field ( first ) );

}

bool code::arm_assemble_join ( encode_output& out ) {

	int32_t at = out.bytes.count ( ) - 8;
	uint32_t words [ 2 ];

	stock::bytes_copy ( words, out.bytes.data ( ) + at, 8 );

	uint32_t kind = words [ 0 ] & 0xFFC00000u;
	uint32_t lanes = words [ 0 ] >> 26 & 1u;
	uint32_t log = words [ 0 ] >> 30;
	uint32_t opcode = words [ 0 ] >> 22 & 3u;
	uint32_t base = words [ 0 ] >> 5 & 31u;
	bool whole = lanes != 0 && log == 0 && opcode > 1;
	bool loads = ( opcode & 1u ) != 0;

	if ( kind != ( words [ 1 ] & 0xFFC00000u ) || ( words [ 0 ] & ARM_ASSEMBLE_NUMBERED ) != ARM_ASSEMBLE_NUMBERED_KIND || base != ( words [ 1 ] >> 5 & 31u ) || ( !whole && ( log < 2 || opcode > 1 ) ) )
		return false;

	int32_t places [ 2 ] = { static_cast < int32_t > ( words [ 0 ] >> 10 & 0xFFFu ), static_cast < int32_t > ( words [ 1 ] >> 10 & 0xFFFu ) };
	int32_t low = places [ 0 ] < places [ 1 ] ? 0 : 1;
	uint32_t first = words [ low ] & 31u;
	uint32_t second = words [ 1 - low ] & 31u;

	if ( places [ 1 - low ] != places [ low ] + 1 || places [ low ] > 63 || ( loads && ( first == second || ( lanes == 0 && ( words [ 0 ] & 31u ) == base ) ) ) )
		return false;

	uint32_t width = whole ? 0x80000000u : lanes != 0 ? ( log - 2 ) << 30 : ( log - 2 ) << 31;
	uint32_t word = 0x29000000u | width | lanes << 26 | ( loads ? 0x00400000u : 0u ) | static_cast < uint32_t > ( places [ low ] ) << 15 | second << 10 | base << 5 | first;

	out.bytes.resize ( at );
	arm_encode_word ( out, word );

	if ( !out.places.empty ( ) && out.places.back ( ).offset == at + 4 )
		out.places.pop ( );

	return true;

}

void code::arm_assemble_probe ( encode_output& out, int64_t size ) {

	int64_t pages = size / ARM_ASSEMBLE_PAGE;

	if ( pages <= ARM_ASSEMBLE_SINGLE_PROBES ) {

		for ( int64_t i = 1; i <= pages; i++ ) {

			arm_encode_sum ( out, ARM_X16, ARM_SP, -i * ARM_ASSEMBLE_PAGE, ARM_X17 );
			arm_encode_word ( out, 0xF9400000u | ARM_X16 << 5 | 31u );

		}

		return;

	}

	arm_encode_sum ( out, ARM_X16, ARM_SP, -pages * ARM_ASSEMBLE_PAGE, ARM_X17 );
	arm_encode_sum ( out, ARM_X17, ARM_SP, 0, ARM_X17 );
	arm_encode_sum ( out, ARM_X17, ARM_X17, -ARM_ASSEMBLE_PAGE, ARM_X17 );
	arm_encode_word ( out, 0xF9400000u | ARM_X17 << 5 | 31u );
	arm_encode_word ( out, ARM_ENCODE_WIDE | ARM_SUBS | ARM_X16 << 16 | ARM_X17 << 5 | 31u );
	arm_encode_word ( out, ARM_BRANCH_IF | ( static_cast < uint32_t > ( -3 ) & 0x7FFFFu ) << 5 | ARM_CC_NE );

}

bool code::arm_assemble_together ( const arm_assemble_frame& frame, int32_t first, int32_t second ) {

	return second >= 0 && ( first >= ARM_V0 ) == ( second >= ARM_V0 ) && ( !frame.coded || second == first + 1 );

}

void code::arm_assemble_note ( const encode_output& out, int32_t before, const arm_unwinding_step& step, stock::list < arm_unwinding_step >& into ) {

	for ( int32_t i = before + 4; i < out.bytes.count ( ); i += 4 )
		into.push ( arm_unwinding_step ( ) );

	into.push ( step );

}

void code::arm_assemble_cookie ( encode_output& out, const arm_assemble_frame& frame ) {

	if ( frame.cookie < 0 )
		return;

	arm_encode_symbol ( out, ARM_ENCODE_PAGE, frame.cookie_symbol, 0 );
	arm_encode_word ( out, ARM_ASSEMBLE_COOKIE_PAGE );
	arm_encode_symbol ( out, ARM_ENCODE_PAGE_LOAD, frame.cookie_symbol, 0 );
	arm_encode_word ( out, ARM_ASSEMBLE_COOKIE_LOAD );
	arm_encode_word ( out, ARM_ASSEMBLE_COOKIE_MIX | frame.base << 5 );
	arm_encode_memory ( out, ARM_STORE_NUMBER, ARM_STORE_NEAR, ARM_STORE_INDEXED, 8, ARM_X16, machine_memory ( frame.base, frame.cookie, 8 ) );

}

void code::arm_assemble_check ( encode_output& out, const arm_assemble_frame& frame ) {

	if ( frame.cookie < 0 )
		return;

	arm_encode_memory ( out, ARM_LOAD_NUMBER, ARM_LOAD_NEAR, ARM_LOAD_INDEXED, 8, ARM_X17, machine_memory ( frame.base, frame.cookie, 8 ) );
	arm_encode_symbol ( out, ARM_ENCODE_PAGE, frame.cookie_symbol, 0 );
	arm_encode_word ( out, ARM_ASSEMBLE_COOKIE_PAGE );
	arm_encode_symbol ( out, ARM_ENCODE_PAGE_LOAD, frame.cookie_symbol, 0 );
	arm_encode_word ( out, ARM_ASSEMBLE_COOKIE_LOAD );
	arm_encode_word ( out, ARM_ASSEMBLE_COOKIE_MIX | frame.base << 5 );
	arm_encode_word ( out, ARM_ASSEMBLE_COOKIE_COMPARE );
	arm_encode_word ( out, ARM_ASSEMBLE_COOKIE_SAME );
	arm_encode_word ( out, ARM_ASSEMBLE_COOKIE_CODE );
	arm_encode_word ( out, ARM_FAST_FAIL );

}

void code::arm_assemble_resize ( encode_output& out, int64_t size ) {

	int64_t most = size < 0 ? -size : size;

	if ( most >= 16777216 || most % ARM_ASSEMBLE_PAGE == 0 || most < ARM_ASSEMBLE_PAGE ) {

		arm_encode_sum ( out, ARM_SP, ARM_SP, size, ARM_X16 );

		return;

	}

	arm_encode_sum ( out, ARM_X16, ARM_SP, size, ARM_X17 );
	arm_encode_sum ( out, ARM_SP, ARM_X16, 0, ARM_X17 );

}

void code::arm_assemble_prologue ( encode_output& out, arm_assemble_frame& frame ) {

	frame.entry.clear ( );

	for ( int32_t i = 0; i < frame.kept_count; i += 2 ) {

		int32_t first = frame.kept [ i ];
		int32_t second = i + 1 < frame.kept_count ? frame.kept [ i + 1 ] : -1;
		int32_t before = out.bytes.count ( );

		if ( i == 0 ) {

			arm_assemble_pair ( out, ARM_ASSEMBLE_PAIR_PUSH, first, second, -frame.kept_size );
			arm_assemble_note ( out, before, arm_unwinding_saved ( first, second, frame.kept_size, true ), frame.entry );
			out.moves.push ( { out.bytes.count ( ), frame_move::GROWN, -1, frame.kept_size } );

		} else if ( arm_assemble_together ( frame, first, second ) ) {

			arm_assemble_pair ( out, ARM_ASSEMBLE_PAIR_STORE, first, second, i * 8 );
			arm_assemble_note ( out, before, arm_unwinding_saved ( first, second, i * 8, false ), frame.entry );

		} else {

			arm_encode_memory ( out, ARM_STORE_NUMBER, ARM_STORE_NEAR, ARM_STORE_INDEXED, 8, first, machine_memory ( ARM_SP, i * 8, 8 ) );
			arm_assemble_note ( out, before, arm_unwinding_saved ( first, -1, i * 8, false ), frame.entry );

			if ( second >= 0 ) {

				arm_encode_memory ( out, ARM_STORE_NUMBER, ARM_STORE_NEAR, ARM_STORE_INDEXED, 8, second, machine_memory ( ARM_SP, i * 8 + 8, 8 ) );
				frame.entry.push ( arm_unwinding_saved ( second, -1, i * 8 + 8, false ) );

			}

		}

		out.moves.push ( { out.bytes.count ( ), frame_move::SAVED, first, frame.kept_size - i * 8 } );

		if ( second >= 0 )
			out.moves.push ( { out.bytes.count ( ), frame_move::SAVED, second, frame.kept_size - i * 8 - 8 } );

	}

	if ( frame.kept_count > 0 && !frame.takes_stack ) {

		arm_encode_sum ( out, ARM_X29, ARM_SP, 0, ARM_X16 );
		frame.entry.push ( arm_unwinding_one ( ARM_UNWINDING_FRAME ) );

	}

	if ( frame.size > 0 ) {

		int32_t before = out.bytes.count ( );

		if ( frame.size >= ARM_ASSEMBLE_PAGE )
			arm_assemble_probe ( out, frame.size );

		arm_assemble_resize ( out, -frame.size );
		arm_assemble_note ( out, before, arm_unwinding_grown ( frame.size ), frame.entry );
		out.moves.push ( { out.bytes.count ( ), frame_move::GROWN, -1, frame.size + frame.kept_size } );

	}

	if ( frame.takes_stack ) {

		arm_encode_sum ( out, ARM_X29, ARM_SP, 0, ARM_X16 );
		frame.entry.push ( arm_unwinding_one ( ARM_UNWINDING_FRAME ) );
		out.moves.push ( { out.bytes.count ( ), frame_move::BASED, ARM_X29 } );

	}

}

void code::arm_assemble_epilogue ( encode_output& out, arm_assemble_frame& frame ) {

	out.leaves.push ( out.bytes.count ( ) );
	frame.leaving.clear ( );

	if ( frame.takes_stack ) {

		arm_encode_sum ( out, ARM_SP, ARM_X29, 0, ARM_X16 );
		frame.leaving.push ( arm_unwinding_one ( ARM_UNWINDING_FRAME ) );

	}

	out.moves.push ( { out.bytes.count ( ), frame_move::LEAVING } );

	if ( frame.size > 0 ) {

		int32_t before = out.bytes.count ( );

		arm_assemble_resize ( out, frame.size );
		arm_assemble_note ( out, before, arm_unwinding_grown ( frame.size ), frame.leaving );

	}

	if ( frame.size > 0 || frame.takes_stack )
		out.moves.push ( { out.bytes.count ( ), frame_move::SHRUNK, -1, frame.kept_size } );

	for ( int32_t i = ( frame.kept_count + 1 ) / 2 * 2 - 2; i >= 0; i -= 2 ) {

		int32_t first = frame.kept [ i ];
		int32_t second = i + 1 < frame.kept_count ? frame.kept [ i + 1 ] : -1;
		int32_t before = out.bytes.count ( );

		if ( i == 0 ) {

			arm_assemble_pair ( out, ARM_ASSEMBLE_PAIR_POP, first, second, frame.kept_size );
			arm_assemble_note ( out, before, arm_unwinding_saved ( first, second, frame.kept_size, true ), frame.leaving );

		} else if ( arm_assemble_together ( frame, first, second ) ) {

			arm_assemble_pair ( out, ARM_ASSEMBLE_PAIR_LOAD, first, second, i * 8 );
			arm_assemble_note ( out, before, arm_unwinding_saved ( first, second, i * 8, false ), frame.leaving );

		} else {

			arm_encode_memory ( out, ARM_LOAD_NUMBER, ARM_LOAD_NEAR, ARM_LOAD_INDEXED, 8, first, machine_memory ( ARM_SP, i * 8, 8 ) );
			arm_assemble_note ( out, before, arm_unwinding_saved ( first, -1, i * 8, false ), frame.leaving );

			if ( second >= 0 ) {

				arm_encode_memory ( out, ARM_LOAD_NUMBER, ARM_LOAD_NEAR, ARM_LOAD_INDEXED, 8, second, machine_memory ( ARM_SP, i * 8 + 8, 8 ) );
				frame.leaving.push ( arm_unwinding_saved ( second, -1, i * 8 + 8, false ) );

			}

		}

		out.moves.push ( { out.bytes.count ( ), frame_move::RESTORED, first } );

		if ( second >= 0 )
			out.moves.push ( { out.bytes.count ( ), frame_move::RESTORED, second } );

		if ( i == 0 )
			out.moves.push ( { out.bytes.count ( ), frame_move::SHRUNK, -1, 0 } );

	}

	arm_encode_word ( out, ARM_RETURN );
	out.moves.push ( { out.bytes.count ( ), frame_move::LEFT } );

}

void code::arm_assemble_name_handler ( const ir_function& from, assembled_function& out ) {

	out.unwind [ 2 ] |= ARM_UNWINDING_HANDLER;
	out.unwind_relocations.push ( { out.unwind.count ( ), from.handler } );
	assemble_push32 ( out.unwind, 0 );

}

bool code::arm_assemble_body ( machine_function& from, arm_assemble_frame& frame, const stock::list < uint8_t >& short_jumps, encode_output& out, stock::list < int32_t >& block_offsets, stock::list < int32_t >& jump_fixups, stock::list < int32_t >& landing, stock::writer& why ) {

	int32_t blocks = from.blocks.count ( );
	stock::list < int32_t > next;
	int32_t ordinal = 0;
	int32_t last_guarded = -1;

	out.bytes.clear ( );
	out.fixups.clear ( );
	out.places.clear ( );
	out.moves.clear ( );
	out.leaves.clear ( );
	out.guards.clear ( );
	block_offsets.fill ( blocks, 0 );
	jump_fixups.clear ( );
	landing.clear ( );
	next.fill ( blocks, -1 );

	for ( int32_t b = blocks - 1, following = -1; b >= 0; b-- ) {

		next [ b ] = following;

		if ( !from.blocks [ b ].code.empty ( ) )
			following = b;

	}

	arm_assemble_prologue ( out, frame );
	arm_assemble_cookie ( out, frame );

	for ( int32_t b = 0; b < blocks; b++ ) {

		block_offsets [ b ] = out.bytes.count ( );

		int32_t joined = -1;

		for ( const machine_instruction& given : from.blocks [ b ].code ) {

			if ( given.place >= 0 && ( out.places.empty ( ) || out.places.back ( ).place != given.place ) )
				out.places.push ( { out.bytes.count ( ), given.place } );

			if ( given.op == machine_op::RET ) {

				if ( out.bytes.count ( ) == last_guarded )
					arm_encode_word ( out, ARM_NOTHING );

				arm_assemble_check ( out, frame );
				arm_assemble_epilogue ( out, frame );

				continue;

			}

			if ( given.op == machine_op::JMP && given.target == next [ b ] && &given == &from.blocks [ b ].code.back ( ) )
				continue;

			if ( given.op == machine_op::RAW ) {

				assemble_listing ( out, from.listings [ given.target ] );

				continue;

			}

			machine_instruction one = given;
			bool jump = one.op == machine_op::JCC || one.op == machine_op::JMP;
			bool short_jump = jump && ordinal < short_jumps.count ( ) && short_jumps [ ordinal ] != 0;

			if ( !arm_assemble_resolve ( one.a, from, frame ) || !arm_assemble_resolve ( one.b, from, frame ) ) {

				why.add ( "a stack slot is out of range" );

				return false;

			}

			int32_t fixups_before = out.fixups.count ( );
			int32_t before = out.bytes.count ( );

			if ( !arm_encode_one ( out, one, short_jump ) ) {

				why.add ( "cannot encode " ).add ( machine_op_name ( one.op ) );

				return false;

			}

			if ( from.merges && !one.steady && ( one.op == machine_op::ARM_LOAD || one.op == machine_op::ARM_STORE ) && fixups_before == out.fixups.count ( ) && out.bytes.count ( ) == before + 4 )
				joined = joined == before - 4 && arm_assemble_join ( out ) ? -1 : before;

			if ( one.unwind >= 0 ) {

				landing.push ( out.bytes.count ( ) );
				landing.push ( one.unwind );
				landing.push ( one.pad );

			}

			if ( one.op == machine_op::CALL && ( one.unwind >= 0 || from.blocks [ b ].guard >= 0 ) )
				last_guarded = out.bytes.count ( );

			if ( jump ) {

				for ( int32_t f = fixups_before; f < out.fixups.count ( ); f++ ) {

					jump_fixups.push ( f );
					jump_fixups.push ( ordinal );

				}

				ordinal++;

			}

		}

		if ( from.blocks [ b ].guard >= 0 )
			assemble_guarded ( out, block_offsets [ b ], from.blocks [ b ].guard );

	}

	return true;

}

bool code::arm_assemble_aims ( uint8_t kind, int64_t distance ) {

	int64_t most = kind == ARM_ENCODE_BRANCH ? 1ll << 27 : kind == ARM_ENCODE_BRANCH_SHORT ? 1ll << 20 : 1ll << 15;

	return distance >= -most && distance < most;

}

void code::arm_assemble_aim ( encode_output& out, const encode_fixup& fixup, int64_t distance ) {

	uint32_t steps = static_cast < uint32_t > ( distance / 4 );
	uint32_t field = fixup.kind == ARM_ENCODE_BRANCH ? steps & 0x03FFFFFFu : fixup.kind == ARM_ENCODE_BRANCH_SHORT ? ( steps & 0x7FFFFu ) << 5 : ( steps & 0x3FFFu ) << 5;

	for ( int32_t k = 0; k < 4; k++ )
		out.bytes [ fixup.offset + k ] |= static_cast < uint8_t > ( field >> ( k * 8 ) );

}

void code::arm_assemble_relocate ( const encode_output& encoded, assembled_function& out ) {

	out.bytes = encoded.bytes;
	out.relocations.clear ( );

	for ( const encode_fixup& fixup : encoded.fixups ) {

		if ( fixup.symbol < 0 )
			continue;

		assembled_relocation& made = out.relocations.emplace ( );

		made.offset = fixup.offset;
		made.symbol = fixup.symbol;
		made.kind = fixup.kind;
		made.addend = fixup.addend;

	}

}

bool code::arm_assemble_function ( machine_function& from, int32_t cookie_symbol, assembled_function& out, stock::writer& why ) {

	arm_assemble_frame frame;
	stock::list < uint8_t > short_jumps;
	encode_output encoded;
	stock::list < int32_t > offsets;
	stock::list < int32_t > jump_fixups;
	stock::list < int32_t > landing;
	int32_t jumps = 0;

	arm_assemble_layout ( from, cookie_symbol, frame );

	if ( frame.size > ASSEMBLE_MOST_FRAME ) {

		why.add ( "its local variables take more than 2 GB" );

		return false;

	}

	for ( const machine_block& block : from.blocks )
		for ( const machine_instruction& one : block.code )
			if ( one.op == machine_op::JCC || one.op == machine_op::JMP )
				jumps++;

	short_jumps.fill ( jumps, 1 );

	for ( bool changed = true; changed; ) {

		changed = false;

		if ( !arm_assemble_body ( from, frame, short_jumps, encoded, offsets, jump_fixups, landing, why ) )
			return false;

		for ( int32_t i = 0; i < jump_fixups.count ( ); i += 2 ) {

			const encode_fixup& fixup = encoded.fixups [ jump_fixups [ i ] ];

			if ( arm_assemble_aims ( fixup.kind, offsets [ fixup.label ] - fixup.offset ) )
				continue;

			if ( !fixup.short_jump ) {

				why.add ( "a jump reaches farther than 128 MB" );

				return false;

			}

			short_jumps [ jump_fixups [ i + 1 ] ] = 0;
			changed = true;

		}

	}

	for ( int32_t i = 0; i < jump_fixups.count ( ); i += 2 ) {

		const encode_fixup& fixup = encoded.fixups [ jump_fixups [ i ] ];

		arm_assemble_aim ( encoded, fixup, offsets [ fixup.label ] - fixup.offset );

	}

	arm_assemble_relocate ( encoded, out );
	out.places = stock::move ( encoded.places );
	out.moves = stock::move ( encoded.moves );
	out.guards = stock::move ( encoded.guards );
	out.homes.clear ( );

	for ( int32_t slot : from.homes )
		out.homes.push ( slot >= 0 ? from.slots [ slot ].offset : -1 );

	out.frame = frame.size;
	out.landing.clear ( );
	out.exception_offset = from.exception_slot >= 0 && from.exception_slot < from.slots.count ( ) ? from.slots [ from.exception_slot ].offset - frame.size - frame.kept_size : -1;

	for ( int32_t i = 0; i < landing.count ( ); i += 3 ) {

		out.landing.push ( landing [ i ] );
		out.landing.push ( offsets [ landing [ i + 1 ] ] );
		out.landing.push ( landing [ i + 2 ] );

	}

	out.outgoing = frame.outgoing;
	out.based = frame.base == ARM_X29;

	if ( from.coded ) {

		out.above = frame.size + frame.kept_size;

		if ( !arm_unwinding_write ( frame.entry, frame.leaving, encoded.leaves, out.bytes.count ( ), out.unwind ) ) {

			why.add ( "its code is too long for unwind data" );

			return false;

		}

	}

	return true;

}