#include "code/compile/back/x64/x64_assemble/x64_assemble.h"

void code::x64_assemble_layout ( machine_function& from, int32_t cookie_symbol, x64_assemble_frame& frame ) {

	const int32_t order [ 8 ] = { MACHINE_RBX, MACHINE_RBP, MACHINE_RSI, MACHINE_RDI, MACHINE_R12, MACHINE_R13, MACHINE_R14, MACHINE_R15 };

	frame.takes_stack = from.takes_stack;

	if ( from.based ) {

		from.saved |= 1u << MACHINE_RBP;
		frame.base = MACHINE_RBP;

	}

	frame.push_count = 0;
	frame.vector_count = 0;

	for ( int32_t reg : order )
		if ( from.saved & ( 1u << reg ) )
			frame.pushed [ frame.push_count++ ] = reg;

	for ( int32_t reg = MACHINE_XMM6; reg <= MACHINE_XMM15; reg++ )
		if ( from.saved & ( 1u << reg ) )
			frame.vectors [ frame.vector_count++ ] = reg;

	int64_t offset = from.calls ? from.outgoing : 0;

	offset = ( offset + 15 ) / 16 * 16;
	frame.outgoing = offset;

	for ( int32_t i = 0; i < frame.vector_count; i++ ) {

		frame.vector_offsets [ i ] = static_cast < int32_t > ( offset );
		offset += 16;

	}

	for ( machine_slot& slot : from.slots ) {

		int32_t align = slot.align > 0 ? slot.align : 1;

		if ( align > 16 )
			align = 16;

		offset = ( offset + align - 1 ) / align * align;
		slot.offset = offset;
		offset += slot.size > 0 ? slot.size : 1;

	}

	frame.cookie = -1;
	frame.cookie_symbol = from.guarded ? cookie_symbol : -1;

	if ( frame.cookie_symbol >= 0 ) {

		offset = ( offset + 7 ) / 8 * 8;
		frame.cookie = offset;
		offset += 8;

	}

	if ( offset == 0 && !from.calls )
		return;

	int64_t pushes = 8 * frame.push_count;

	frame.size = ( offset + pushes + 8 + 15 ) / 16 * 16 - pushes - 8;

	if ( frame.size < 0 )
		frame.size += 16;

}

bool code::x64_assemble_resolve ( machine_operand& operand, const machine_function& from, const x64_assemble_frame& frame ) {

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
		operand.value += frame.size + 8 * frame.push_count + 8 + operand.incoming;
		operand.incoming = MACHINE_NOT_INCOMING;

	}

	return true;

}

bool code::x64_assemble_prologue ( encode_output& out, const x64_assemble_frame& frame, stock::list < uint8_t >& codes, int32_t& prologue ) {

	machine_instruction one;

	codes.clear ( );

	for ( int32_t i = 0; i < frame.push_count; i++ ) {

		one = machine_instruction ( );
		one.op = machine_op::PUSH;
		one.a = machine_register ( frame.pushed [ i ], 8 );

		if ( !x64_encode_one ( out, one, false ) )
			return false;

		codes.push ( static_cast < uint8_t > ( out.bytes.count ( ) ) );
		codes.push ( static_cast < uint8_t > ( 0 | ( frame.pushed [ i ] << 4 ) ) );
		codes.push ( 0 );
		out.moves.push ( { out.bytes.count ( ), frame_move::PUSHED, frame.pushed [ i ], 16 + 8 * i } );

	}

	if ( frame.size > 0 ) {

		int64_t pages = frame.size / X64_ASSEMBLE_PAGE;

		if ( pages > X64_ASSEMBLE_SINGLE_PROBES ) {

			one = machine_instruction ( );
			one.op = machine_op::PROBE;
			one.a = machine_immediate ( pages * X64_ASSEMBLE_PAGE, 4 );

			if ( !x64_encode_one ( out, one, false ) )
				return false;

			pages = 0;

		}

		for ( int64_t probe = X64_ASSEMBLE_PAGE; probe <= pages * X64_ASSEMBLE_PAGE; probe += X64_ASSEMBLE_PAGE ) {

			one = machine_instruction ( );
			one.op = machine_op::MOV;
			one.size = 8;
			one.a = machine_register ( MACHINE_R11, 8 );
			one.b = machine_memory ( MACHINE_RSP, -probe, 8 );

			if ( !x64_encode_one ( out, one, false ) )
				return false;

		}

		one = machine_instruction ( );
		one.op = machine_op::SUB;
		one.size = 8;
		one.a = machine_register ( MACHINE_RSP, 8 );
		one.b = machine_immediate ( frame.size, 8 );

		if ( !x64_encode_one ( out, one, false ) )
			return false;

		out.moves.push ( { out.bytes.count ( ), frame_move::GROWN, -1, frame.size + 8 * frame.push_count + 8 } );

		codes.push ( static_cast < uint8_t > ( out.bytes.count ( ) ) );

		if ( frame.size <= 128 ) {

			codes.push ( static_cast < uint8_t > ( 2 | ( ( frame.size / 8 - 1 ) << 4 ) ) );
			codes.push ( 0 );

		} else if ( frame.size <= 524280 ) {

			codes.push ( 1 );
			codes.push ( 1 );
			codes.push ( static_cast < uint8_t > ( ( frame.size / 8 ) & 0xFF ) );
			codes.push ( static_cast < uint8_t > ( ( frame.size / 8 ) >> 8 ) );

		} else {

			codes.push ( static_cast < uint8_t > ( 1 | ( 1 << 4 ) ) );
			codes.push ( 2 );

			for ( int32_t k = 0; k < 4; k++ )
				codes.push ( static_cast < uint8_t > ( ( frame.size >> ( k * 8 ) ) & 0xFF ) );

		}

	}

	if ( frame.base == MACHINE_RBP ) {

		one = machine_instruction ( );
		one.op = machine_op::MOV;
		one.size = 8;
		one.a = machine_register ( MACHINE_RBP, 8 );
		one.b = machine_register ( MACHINE_RSP, 8 );

		if ( !x64_encode_one ( out, one, false ) )
			return false;

		codes.push ( static_cast < uint8_t > ( out.bytes.count ( ) ) );
		codes.push ( X64_ASSEMBLE_SET_FRAME );
		codes.push ( 0 );
		out.moves.push ( { out.bytes.count ( ), frame_move::BASED, MACHINE_RBP } );

	}

	for ( int32_t i = 0; i < frame.vector_count; i++ ) {

		one = machine_instruction ( );
		one.op = machine_op::MOVAPS;
		one.size = 16;
		one.a = machine_memory ( MACHINE_RSP, frame.vector_offsets [ i ], 16 );
		one.b = machine_register ( frame.vectors [ i ], 16 );

		if ( !x64_encode_one ( out, one, false ) )
			return false;

		codes.push ( static_cast < uint8_t > ( out.bytes.count ( ) ) );
		codes.push ( static_cast < uint8_t > ( 8 | ( ( frame.vectors [ i ] - MACHINE_XMM0 ) << 4 ) ) );
		codes.push ( 1 );
		codes.push ( static_cast < uint8_t > ( ( frame.vector_offsets [ i ] / 16 ) & 0xFF ) );
		codes.push ( static_cast < uint8_t > ( ( frame.vector_offsets [ i ] / 16 ) >> 8 ) );

	}

	prologue = out.bytes.count ( );

	if ( prologue > 255 )
		return false;

	if ( frame.cookie >= 0 ) {

		one = machine_instruction ( );
		one.op = machine_op::MOV;
		one.size = 8;
		one.a = machine_register ( MACHINE_RAX, 8 );
		one.b = machine_symbol_memory ( frame.cookie_symbol, 0, 8 );

		if ( !x64_encode_one ( out, one, false ) )
			return false;

		one.op = machine_op::XOR;
		one.b = machine_register ( MACHINE_RSP, 8 );

		if ( !x64_encode_one ( out, one, false ) )
			return false;

		one.op = machine_op::MOV;
		one.a = machine_memory ( MACHINE_RSP, frame.cookie, 8 );
		one.b = machine_register ( MACHINE_RAX, 8 );

		if ( !x64_encode_one ( out, one, false ) )
			return false;

	}

	return true;

}

bool code::x64_assemble_epilogue ( encode_output& out, const x64_assemble_frame& frame, int32_t fail_label ) {

	machine_instruction one;

	if ( frame.takes_stack ) {

		one.op = machine_op::MOV;
		one.size = 8;
		one.a = machine_register ( MACHINE_RSP, 8 );
		one.b = machine_register ( MACHINE_RBP, 8 );

		if ( !x64_encode_one ( out, one, false ) )
			return false;

	}

	out.moves.push ( { out.bytes.count ( ), frame_move::LEAVING } );

	if ( frame.cookie >= 0 ) {

		one.op = machine_op::MOV;
		one.size = 8;
		one.a = machine_register ( MACHINE_RCX, 8 );
		one.b = machine_memory ( MACHINE_RSP, frame.cookie, 8 );

		if ( !x64_encode_one ( out, one, false ) )
			return false;

		one.op = machine_op::XOR;
		one.b = machine_register ( MACHINE_RSP, 8 );

		if ( !x64_encode_one ( out, one, false ) )
			return false;

		one.op = machine_op::CMP;
		one.b = machine_symbol_memory ( frame.cookie_symbol, 0, 8 );

		if ( !x64_encode_one ( out, one, false ) )
			return false;

		one = machine_instruction ( );
		one.op = machine_op::JCC;
		one.condition = MACHINE_CC_NE;
		one.target = fail_label;

		if ( !x64_encode_one ( out, one, false ) )
			return false;

	}

	for ( int32_t i = 0; i < frame.vector_count; i++ ) {

		one = machine_instruction ( );
		one.op = machine_op::MOVAPS;
		one.size = 16;
		one.a = machine_register ( frame.vectors [ i ], 16 );
		one.b = machine_memory ( MACHINE_RSP, frame.vector_offsets [ i ], 16 );

		if ( !x64_encode_one ( out, one, false ) )
			return false;

	}

	if ( frame.size > 0 ) {

		one = machine_instruction ( );
		one.op = machine_op::ADD;
		one.size = 8;
		one.a = machine_register ( MACHINE_RSP, 8 );
		one.b = machine_immediate ( frame.size, 8 );

		if ( !x64_encode_one ( out, one, false ) )
			return false;

		out.moves.push ( { out.bytes.count ( ), frame_move::SHRUNK, -1, 8 * frame.push_count + 8 } );

	}

	for ( int32_t i = frame.push_count - 1; i >= 0; i-- ) {

		one = machine_instruction ( );
		one.op = machine_op::POP;
		one.a = machine_register ( frame.pushed [ i ], 8 );

		if ( !x64_encode_one ( out, one, false ) )
			return false;

		out.moves.push ( { out.bytes.count ( ), frame_move::POPPED, frame.pushed [ i ], 8 + 8 * i } );

	}

	encode_byte ( out, 0xC3 );
	out.moves.push ( { out.bytes.count ( ), frame_move::LEFT } );

	return true;

}

bool code::x64_assemble_body ( machine_function& from, const x64_assemble_frame& frame, const stock::list < uint8_t >& short_jumps, encode_output& out, stock::list < int32_t >& block_offsets, stock::list < int32_t >& jump_fixups, stock::list < int32_t >& landing, int32_t& prologue, stock::list < uint8_t >& codes, stock::writer& why ) {

	int32_t blocks = from.blocks.count ( );
	int32_t fail_label = blocks;
	stock::list < int32_t > next;
	int32_t ordinal = 0;
	int32_t last_guarded = -1;

	out.bytes.clear ( );
	out.fixups.clear ( );
	out.places.clear ( );
	out.moves.clear ( );
	out.guards.clear ( );
	block_offsets.fill ( blocks + 1, 0 );
	jump_fixups.clear ( );
	landing.clear ( );
	next.fill ( blocks, -1 );

	for ( int32_t b = blocks - 1, following = -1; b >= 0; b-- ) {

		next [ b ] = following;

		if ( !from.blocks [ b ].code.empty ( ) )
			following = b;

	}

	if ( !x64_assemble_prologue ( out, frame, codes, prologue ) ) {

		why.add ( "the prologue cannot be encoded" );

		return false;

	}

	for ( int32_t b = 0; b < blocks; b++ ) {

		block_offsets [ b ] = out.bytes.count ( );

		for ( const machine_instruction& given : from.blocks [ b ].code ) {

			if ( given.place >= 0 && ( out.places.empty ( ) || out.places.back ( ).place != given.place ) )
				out.places.push ( { out.bytes.count ( ), given.place } );

			if ( given.op == machine_op::RET ) {

				if ( out.bytes.count ( ) == last_guarded )
					encode_byte ( out, 0x90 );

				if ( !x64_assemble_epilogue ( out, frame, fail_label ) ) {

					why.add ( "the epilogue cannot be encoded" );

					return false;

				}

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

			if ( !x64_assemble_resolve ( one.a, from, frame ) || !x64_assemble_resolve ( one.b, from, frame ) ) {

				why.add ( "a stack slot is out of range" );

				return false;

			}

			int32_t fixups_before = out.fixups.count ( );

			if ( !x64_encode_one ( out, one, short_jump ) ) {

				why.add ( "cannot encode " ).add ( machine_op_name ( one.op ) );

				return false;

			}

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

	block_offsets [ fail_label ] = out.bytes.count ( );

	for ( int32_t f = 0; f < out.fixups.count ( ); f++ ) {

		if ( out.fixups [ f ].label != fail_label )
			continue;

		jump_fixups.push ( f );
		jump_fixups.push ( -1 );

	}

	if ( frame.cookie >= 0 ) {

		const uint8_t fail [ 7 ] = { 0xB9, 0x02, 0x00, 0x00, 0x00, 0xCD, 0x29 };

		for ( uint8_t one : fail )
			encode_byte ( out, one );

	}

	return true;

}

void code::x64_assemble_unwind ( const stock::list < uint8_t >& codes, int32_t prologue, bool based, stock::list < uint8_t >& out ) {

	stock::list < int32_t > starts;

	for ( int32_t at = 0; at < codes.count ( ); ) {

		starts.push ( at );
		at += 3 + codes [ at + 2 ] * 2;

	}

	stock::list < uint8_t > slots;

	for ( int32_t i = starts.count ( ) - 1; i >= 0; i-- ) {

		int32_t at = starts [ i ];

		slots.push ( codes [ at ] );
		slots.push ( codes [ at + 1 ] );

		for ( int32_t k = 0; k < codes [ at + 2 ] * 2; k++ )
			slots.push ( codes [ at + 3 + k ] );

	}

	int32_t count = slots.count ( ) / 2;

	out.clear ( );
	out.push ( X64_ASSEMBLE_UNWIND_VERSION );
	out.push ( static_cast < uint8_t > ( prologue ) );
	out.push ( static_cast < uint8_t > ( count ) );
	out.push ( based ? MACHINE_RBP : 0 );
	out.add ( slots.data ( ), slots.count ( ) );

	if ( count % 2 == 1 ) {

		out.push ( 0 );
		out.push ( 0 );

	}

}

void code::x64_assemble_name_handler ( const ir_function& from, assembled_function& out ) {

	out.unwind [ 0 ] = static_cast < uint8_t > ( X64_ASSEMBLE_UNWIND_VERSION | ( ( X64_ASSEMBLE_EXCEPTION_HANDLER | X64_ASSEMBLE_UNWIND_HANDLER ) << 3 ) );
	out.unwind_relocations.push ( { out.unwind.count ( ), from.handler } );
	assemble_push32 ( out.unwind, 0 );

}

void code::x64_assemble_relocate ( const encode_output& encoded, assembled_function& out ) {

	out.bytes = encoded.bytes;
	out.relocations.clear ( );

	for ( const encode_fixup& fixup : encoded.fixups ) {

		if ( fixup.symbol < 0 )
			continue;

		for ( int32_t k = 0; k < 4; k++ )
			out.bytes [ fixup.offset + k ] = static_cast < uint8_t > ( ( static_cast < uint64_t > ( fixup.addend ) >> ( k * 8 ) ) & 0xFF );

		assembled_relocation& made = out.relocations.emplace ( );

		made.offset = fixup.offset;
		made.symbol = fixup.symbol;
		made.kind = fixup.kind;

	}

}

bool code::x64_assemble_function ( machine_function& from, int32_t cookie_symbol, assembled_function& out, stock::writer& why ) {

	x64_assemble_frame frame;
	stock::list < uint8_t > short_jumps;
	encode_output encoded;
	stock::list < int32_t > offsets;
	stock::list < int32_t > jump_fixups;
	stock::list < int32_t > landing;
	stock::list < uint8_t > codes;
	int32_t prologue = 0;
	int32_t jumps = 0;

	x64_assemble_layout ( from, cookie_symbol, frame );

	if ( frame.size > ASSEMBLE_MOST_FRAME ) {

		why.add ( "its local variables take more than 2 GB" );

		return false;

	}

	for ( const machine_block& block : from.blocks )
		for ( const machine_instruction& one : block.code )
			if ( one.op == machine_op::JCC || one.op == machine_op::JMP )
				jumps++;

	short_jumps.fill ( jumps, 1 );

	for ( int32_t pass = 0; ; pass++ ) {

		if ( !x64_assemble_body ( from, frame, short_jumps, encoded, offsets, jump_fixups, landing, prologue, codes, why ) )
			return false;

		bool changed = false;

		for ( int32_t i = 0; i < jump_fixups.count ( ); i += 2 ) {

			const encode_fixup& fixup = encoded.fixups [ jump_fixups [ i ] ];
			int32_t ordinal = jump_fixups [ i + 1 ];
			int64_t distance = offsets [ fixup.label ] - ( fixup.offset + ( fixup.short_jump ? 1 : 4 ) );

			if ( fixup.short_jump && ( distance < -128 || distance > 127 ) && ordinal >= 0 ) {

				short_jumps [ ordinal ] = 0;
				changed = true;

			}

		}

		if ( !changed )
			break;

		if ( pass >= ASSEMBLE_MOST_PASSES ) {

			why.add ( "the jumps do not settle" );

			return false;

		}

	}

	for ( int32_t i = 0; i < jump_fixups.count ( ); i += 2 ) {

		const encode_fixup& fixup = encoded.fixups [ jump_fixups [ i ] ];
		int64_t distance = offsets [ fixup.label ] - ( fixup.offset + ( fixup.short_jump ? 1 : 4 ) );

		for ( int32_t k = 0; k < ( fixup.short_jump ? 1 : 4 ); k++ )
			encoded.bytes [ fixup.offset + k ] = static_cast < uint8_t > ( ( static_cast < uint64_t > ( distance ) >> ( k * 8 ) ) & 0xFF );

	}

	x64_assemble_relocate ( encoded, out );
	out.places = stock::move ( encoded.places );
	out.moves = stock::move ( encoded.moves );
	out.guards = stock::move ( encoded.guards );
	out.homes.clear ( );

	for ( int32_t slot : from.homes )
		out.homes.push ( slot >= 0 ? from.slots [ slot ].offset : -1 );

	out.prologue = prologue;
	out.frame = frame.size;
	out.landing.clear ( );
	out.exception_offset = from.exception_slot >= 0 && from.exception_slot < from.slots.count ( ) ? from.slots [ from.exception_slot ].offset : -1;

	for ( int32_t i = 0; i < landing.count ( ); i += 3 ) {

		out.landing.push ( landing [ i ] );
		out.landing.push ( offsets [ landing [ i + 1 ] ] );
		out.landing.push ( landing [ i + 2 ] );

	}

	out.outgoing = frame.outgoing;
	out.based = frame.base == MACHINE_RBP;
	x64_assemble_unwind ( codes, prologue, out.based, out.unwind );

	return true;

}