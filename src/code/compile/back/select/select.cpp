#include "code/compile/back/select/select.h"
#include "code/compile/back/dividing/dividing.h"
#include "code/compile/middle/ssa/ssa.h"
#include "stock/essentials/bits/bits.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

uint8_t code::select_size ( ir_type type ) {

	switch ( type ) {

		case ir_type::B: return 1;
		case ir_type::I8: return 1;
		case ir_type::I16: return 2;
		case ir_type::I32: return 4;
		case ir_type::F32: return 4;
		case ir_type::V128: return 16;
		default: return 8;

	}

}

bool code::select_float ( ir_type type ) {

	return type == ir_type::F32 || type == ir_type::F64 || type == ir_type::V128;

}

uint8_t code::select_kind ( ir_type type ) {

	return type == ir_type::V128 ? MACHINE_LANES : select_float ( type ) ? MACHINE_SCALAR : MACHINE_GENERAL;

}

code::machine_op code::select_move ( ir_type type ) {

	return type == ir_type::V128 ? machine_op::MOVUPS : type == ir_type::F32 ? machine_op::MOVSS : machine_op::MOVSD;

}

uint8_t code::select_condition ( ir_op op ) {

	switch ( op ) {

		case ir_op::EQ: return MACHINE_CC_E;
		case ir_op::NE: return MACHINE_CC_NE;
		case ir_op::LT_S: return MACHINE_CC_L;
		case ir_op::LE_S: return MACHINE_CC_LE;
		case ir_op::GT_S: return MACHINE_CC_G;
		case ir_op::GE_S: return MACHINE_CC_GE;
		case ir_op::LT_U: return MACHINE_CC_B;
		case ir_op::LE_U: return MACHINE_CC_BE;
		case ir_op::GT_U: return MACHINE_CC_A;
		default: return MACHINE_CC_AE;

	}

}

code::machine_instruction& code::select_emit ( select_state& s, machine_op op, uint8_t size, const machine_operand& a, const machine_operand& b ) {

	return machine_add ( *s.into, s.current, op, size, a, b );

}

int32_t code::select_vreg ( select_state& s, int32_t value ) {

	if ( s.vreg [ value ] < 0 )
		s.vreg [ value ] = machine_new_register ( *s.into, select_kind ( s.from->values [ value ].type ) );

	return s.vreg [ value ];

}

int32_t code::select_constant_symbol ( select_state& s, const uint8_t* bytes, int32_t size, int32_t align ) {

	stock::writer name;

	name.add ( "@constant_" ).number ( size ).letter ( '_' );

	for ( int32_t i = size - 1; i >= 0; i-- )
		name.hex ( bytes [ i ], 2 );

	int32_t found = ir_symbol_find ( *s.module, name.get ( ), name.size ( ) );

	if ( found >= 0 )
		return found;

	int32_t made = ir_symbol_add ( *s.module, name.get ( ), name.size ( ), ir_symbol_kind::READ_ONLY );
	ir_symbol& data = s.module->symbols [ made ];

	data.local = true;
	data.defined = true;
	data.align = align;
	data.size = size;
	data.bytes.add ( bytes, size );

	return made;

}

code::machine_operand code::select_constant ( select_state& s, const ir_instruction& one ) {

	uint8_t bytes [ 8 ];
	uint8_t size = select_size ( one.type );

	stock::bytes_copy ( bytes, &one.number, 8 );

	return machine_symbol_memory ( select_constant_symbol ( s, bytes, size, size ), 0, size );

}

int32_t code::select_register ( select_state& s, int32_t value ) {

	const ir_instruction& one = s.from->values [ value ];

	if ( one.op == ir_op::CONSTANT ) {

		int32_t made = machine_new_register ( *s.into, select_kind ( one.type ) );

		if ( select_float ( one.type ) ) {

			if ( one.number == 0 ) {

				select_emit ( s, machine_op::XORPS, 16, machine_register ( made, 16 ), machine_register ( made, 16 ) );

				return made;

			}

			uint8_t size = select_size ( one.type );

			select_emit ( s, select_move ( one.type ), size, machine_register ( made, size ), select_constant ( s, one ) ).steady = true;

			return made;

		}

		uint8_t size = one.type == ir_type::I64 ? 8 : 4;
		int64_t number = one.type == ir_type::I64 ? one.number : static_cast < int64_t > ( static_cast < uint32_t > ( one.number ) );

		if ( number == 0 )
			select_emit ( s, machine_op::XOR, 4, machine_register ( made, 4 ), machine_register ( made, 4 ) );
		else
			select_emit ( s, machine_op::MOV, size, machine_register ( made, size ), machine_immediate ( number, size ) );

		return made;

	}

	if ( one.op == ir_op::SYMBOL ) {

		int32_t made = machine_new_register ( *s.into, false );

		select_emit ( s, machine_op::LEA, 8, machine_register ( made, 8 ), machine_symbol_memory ( static_cast < int32_t > ( one.number ), 0, 8 ) );

		return made;

	}

	if ( select_is_place ( one.op ) ) {

		int32_t made = machine_new_register ( *s.into, false );

		select_emit ( s, machine_op::LEA, 8, machine_register ( made, 8 ), select_memory ( s, value, 8 ) );

		return made;

	}

	return select_vreg ( s, value );

}

bool code::select_is_place ( ir_op op ) {

	return op == ir_op::SLOT || op == ir_op::INCOMING || op == ir_op::OUTGOING;

}

code::machine_operand code::select_incoming ( int64_t offset, uint8_t size ) {

	machine_operand made;

	made.kind = machine_kind::MEMORY;
	made.incoming = offset;
	made.size = size;

	return made;

}

code::machine_operand code::select_operand ( select_state& s, int32_t value, bool immediate ) {

	const ir_instruction& one = s.from->values [ value ];
	uint8_t size = select_size ( one.type );

	if ( one.op == ir_op::LOAD && s.folded [ value ] )
		return select_memory ( s, one.a, size );

	if ( one.op == ir_op::CONSTANT && select_float ( one.type ) && one.number != 0 && s.module->optimize )
		return select_constant ( s, one );

	if ( immediate && one.op == ir_op::CONSTANT && !select_float ( one.type ) ) {

		int64_t number = one.type == ir_type::I64 ? one.number : static_cast < int64_t > ( static_cast < int32_t > ( one.number ) );

		if ( machine_fits_32 ( number ) )
			return machine_immediate ( number, size );

	}

	return machine_register ( select_register ( s, value ), size );

}

code::machine_operand code::select_memory ( select_state& s, int32_t address, uint8_t size ) {

	const ir_instruction& one = s.from->values [ address ];

	if ( one.op == ir_op::SLOT )
		return machine_slot_memory ( s.slot_of [ address ], 0, size );

	if ( one.op == ir_op::INCOMING )
		return select_incoming ( one.number, size );

	if ( one.op == ir_op::OUTGOING )
		return machine_memory ( one.extra == 0 && s.into->takes_stack ? MACHINE_RBP : MACHINE_RSP, one.number, size );

	if ( one.op == ir_op::SYMBOL )
		return machine_symbol_memory ( static_cast < int32_t > ( one.number ), 0, size );

	if ( one.op == ir_op::ADD && one.type == ir_type::I64 ) {

		const ir_instruction& right = s.from->values [ one.b ];

		if ( select_is_offset ( right ) ) {

			const ir_instruction& left = s.from->values [ one.a ];

			if ( select_is_place ( left.op ) || left.op == ir_op::SYMBOL || s.folded [ one.a ] ) {

				machine_operand inner = select_memory ( s, one.a, size );

				inner.value += right.number;

				if ( machine_fits_32 ( inner.value ) )
					return inner;

			}

			return machine_memory ( select_register ( s, one.a ), right.number, size );

		}

		if ( s.module->optimize && !s.folded [ address ] )
			return machine_memory ( select_register ( s, address ), 0, size );

		machine_operand made = s.folded [ one.a ] ? select_memory ( s, one.a, size ) : machine_memory ( select_register ( s, one.a ), 0, size );

		if ( select_is_scale ( *s.from, right ) ) {

			made.index = select_register ( s, right.a );
			made.scale = static_cast < uint8_t > ( s.from->values [ right.b ].number );

			return made;

		}

		made.index = select_register ( s, one.b );
		made.scale = 1;

		return made;

	}

	return machine_memory ( select_register ( s, address ), 0, size );

}

int32_t code::select_split ( select_state& s ) {

	s.into->blocks.emplace ( ).guard = s.into->blocks [ s.current ].guard;

	return s.into->blocks.count ( ) - 1;

}

uint8_t code::select_flags ( select_state& s, const ir_instruction& one ) {

	ir_type type = s.from->values [ one.a ].type;
	uint8_t size = select_size ( type );

	if ( select_float ( type ) ) {

		bool swapped = one.op == ir_op::FLT || one.op == ir_op::FLE;
		int32_t left = select_register ( s, swapped ? one.b : one.a );

		select_emit ( s, type == ir_type::F32 ? machine_op::UCOMISS : machine_op::UCOMISD, size, machine_register ( left, size ), select_operand ( s, swapped ? one.a : one.b, false ) );

		if ( one.op == ir_op::FEQ )
			return one.a == one.b ? MACHINE_CC_NP : MACHINE_CC_E;

		if ( one.op == ir_op::FNE )
			return one.a == one.b ? MACHINE_CC_P : MACHINE_CC_NE;

		return one.op == ir_op::FGT || one.op == ir_op::FLT ? MACHINE_CC_A : MACHINE_CC_AE;

	}

	bool swapped = s.from->values [ one.a ].op == ir_op::CONSTANT && s.from->values [ one.b ].op != ir_op::CONSTANT;
	uint8_t condition = select_condition ( one.op );
	machine_operand a = select_operand ( s, swapped ? one.b : one.a, false );
	machine_operand b = select_operand ( s, swapped ? one.a : one.b, true );

	b.size = size;

	if ( s.module->optimize && a.kind == machine_kind::REGISTER && b.kind == machine_kind::IMMEDIATE && b.value == 0 )
		select_emit ( s, machine_op::TEST, size, a, a );
	else
		select_emit ( s, machine_op::CMP, size, a, b );

	return swapped ? machine_flip ( condition ) : condition;

}

void code::select_compare ( select_state& s, const ir_instruction& one, int32_t yes, int32_t no, int32_t result ) {

	uint8_t condition = select_flags ( s, one );
	bool equal = one.op == ir_op::FEQ && one.a != one.b;
	bool unordered = equal || ( one.op == ir_op::FNE && one.a != one.b );

	auto jump = [ & ] ( uint8_t when, int32_t to ) {

		select_emit ( s, machine_op::JCC, 8, machine_operand ( ), machine_operand ( ) ).condition = when;
		s.into->blocks [ s.current ].code.back ( ).target = to;

	};

	if ( result >= 0 ) {

		select_emit ( s, machine_op::SETCC, 1, machine_register ( result, 1 ), machine_operand ( ) ).condition = condition;

		if ( !unordered )
			return;

		int32_t parity = machine_new_register ( *s.into, false );

		select_emit ( s, machine_op::SETCC, 1, machine_register ( parity, 1 ), machine_operand ( ) ).condition = equal ? MACHINE_CC_NP : MACHINE_CC_P;
		select_emit ( s, equal ? machine_op::AND : machine_op::OR, 1, machine_register ( result, 1 ), machine_register ( parity, 1 ) );

		return;

	}

	if ( unordered ) {

		jump ( MACHINE_CC_NE, equal ? no : yes );
		jump ( MACHINE_CC_P, equal ? no : yes );

	} else {

		jump ( condition, yes );

	}

	select_emit ( s, machine_op::JMP, 8, machine_operand ( ), machine_operand ( ) ).target = equal ? yes : no;

}

void code::select_call ( select_state& s, int32_t value ) {

	const ir_instruction& one = s.from->values [ value ];
	const machine_rules& rules = s.into->rules;
	stock::list < int32_t > registers;
	stock::list < int32_t > targets;
	machine_places used;
	uint32_t reads = 0;
	int32_t callee = -1;

	for ( int32_t i = 0; i < one.count; i++ )
		registers.push ( select_register ( s, s.from->operands [ one.first + i ] ) );

	if ( ( one.flags & IR_DIRECT ) == 0 )
		callee = select_register ( s, one.a );

	for ( int32_t i = 0; i < one.count; i++ ) {

		ir_type type = s.from->values [ s.from->operands [ one.first + i ] ].type;
		uint8_t size = select_size ( type );
		machine_operand place = machine_memory ( MACHINE_RSP, rules.shadow + 8 * used.stacked, size );

		targets.push ( machine_next_place ( rules, used, select_float ( type ) ) );

		if ( targets [ i ] >= 0 )
			continue;

		if ( select_float ( type ) )
			select_emit ( s, type == ir_type::F32 ? machine_op::MOVSS : machine_op::MOVSD, size, place, machine_register ( registers [ i ], size ) );
		else
			select_emit ( s, machine_op::MOV, size < 4 ? 4 : size, place, machine_register ( registers [ i ], size < 4 ? 4 : size ) ).a.size = size < 4 ? 4 : size;

	}

	for ( int32_t i = 0; i < one.count; i++ ) {

		ir_type type = s.from->values [ s.from->operands [ one.first + i ] ].type;
		int32_t target = targets [ i ];

		if ( target < 0 )
			continue;

		select_emit ( s, machine_op::COPY, select_float ( type ) ? 16 : 8, machine_register ( target, select_float ( type ) ? 16 : 8 ), machine_register ( registers [ i ], select_float ( type ) ? 16 : 8 ) );
		reads |= 1u << target;

		if ( ( one.flags & IR_COUNTED ) && select_float ( type ) && rules.shadow > 0 ) {

			select_emit ( s, machine_op::MOVD, 8, machine_register ( rules.integers [ i ], 8 ), machine_register ( registers [ i ], 8 ) );
			reads |= 1u << rules.integers [ i ];

		}

	}

	if ( ( one.flags & IR_COUNTED ) && rules.shadow == 0 ) {

		select_emit ( s, machine_op::MOV, 4, machine_register ( MACHINE_RAX, 4 ), machine_immediate ( used.floats, 4 ) );
		reads |= 1u << MACHINE_RAX;

	}

	machine_instruction& call = select_emit ( s, machine_op::CALL, 8, ( one.flags & IR_DIRECT ) ? machine_symbol_memory ( static_cast < int32_t > ( one.number ), 0, 8 ) : machine_register ( callee, 8 ), machine_operand ( ) );

	call.condition = ( one.flags & IR_DIRECT ) ? 1 : 0;
	call.reads = reads;
	call.clobbers = rules.volatiles;

	if ( one.flags & IR_INVOKE )
		select_unwind ( s, call, static_cast < int32_t > ( one.extra ) );

	s.into->calls = true;

	int64_t outgoing = rules.shadow + 8 * used.stacked;

	if ( outgoing > s.into->outgoing )
		s.into->outgoing = outgoing;

	if ( one.flags & IR_WIDE )
		select_wide ( s, one.flags, one.c, false, reads );

	if ( one.type == ir_type::NONE )
		return;

	int32_t result = select_vreg ( s, value );

	if ( select_float ( one.type ) )
		select_emit ( s, machine_op::COPY, 16, machine_register ( result, 16 ), machine_register ( MACHINE_XMM0, 16 ) );
	else if ( !s.module->optimize && ( one.type == ir_type::I8 || one.type == ir_type::I16 || one.type == ir_type::B ) )
		select_emit ( s, machine_op::MOVZX, 4, machine_register ( result, 4 ), machine_register ( MACHINE_RAX, select_size ( one.type ) ) );
	else
		select_emit ( s, machine_op::COPY, 8, machine_register ( result, 8 ), machine_register ( MACHINE_RAX, 8 ) );

}

void code::select_listing ( select_state& s, const ir_instruction& one ) {

	const ir_listing& listing = s.from->listings [ static_cast < int32_t > ( one.number ) ];
	int32_t inputs = listing.inputs.count ( );
	stock::list < int32_t > given;
	stock::list < machine_operand > targets;
	uint32_t reads = 0;
	uint32_t writes = 0;

	for ( int32_t i = 0; i < inputs; i++ )
		given.push ( select_register ( s, s.from->operands [ one.first + i ] ) );

	for ( int32_t i = 0; i < listing.outputs.count ( ); i++ ) {

		targets.push ( select_memory ( s, s.from->operands [ one.first + inputs + i ], select_size ( listing.stored [ i ] ) ) );
		writes |= 1u << listing.outputs [ i ];

	}

	for ( int32_t i = 0; i < inputs; i++ ) {

		uint8_t width = listing.inputs [ i ] >= MACHINE_XMM0 ? 16 : 8;

		select_emit ( s, machine_op::COPY, width, machine_register ( listing.inputs [ i ], width ), machine_register ( given [ i ], width ) );
		reads |= 1u << listing.inputs [ i ];

	}

	machine_instruction& made = select_emit ( s, machine_op::RAW, 8, machine_operand ( ), machine_operand ( ) );

	made.target = static_cast < int32_t > ( one.number );
	made.reads = reads;
	made.clobbers = listing.clobbers | writes;

	for ( int32_t i = 0; i < targets.count ( ); i++ )
		select_emit ( s, machine_op::MOV, targets [ i ].size, targets [ i ], machine_register ( listing.outputs [ i ], targets [ i ].size ) );

}

int32_t code::select_masked ( select_state& s, int32_t from, int32_t mask, int32_t shift, uint8_t width ) {

	int32_t made = machine_new_register ( *s.into, false );

	select_emit ( s, machine_op::COPY, width, machine_register ( made, width ), machine_register ( from, width ) );

	if ( shift > 0 )
		select_emit ( s, machine_op::SHR, width, machine_register ( made, width ), machine_immediate ( shift, 1 ) );

	select_emit ( s, machine_op::AND, width, machine_register ( made, width ), machine_register ( mask, width ) );

	return made;

}

void code::select_bits ( select_state& s, int32_t value ) {

	const ir_instruction& one = s.from->values [ value ];
	uint8_t width = select_size ( one.type );
	int32_t made = select_vreg ( s, value );
	machine_operand result = machine_register ( made, width );
	machine_operand source = machine_register ( select_register ( s, one.a ), width );

	if ( one.op == ir_op::COUNT_TRAILING ) {

		select_emit ( s, machine_op::BSF, width, result, source );

		return;

	}

	if ( one.op == ir_op::COUNT_LEADING ) {

		select_emit ( s, machine_op::BSR, width, result, source );
		select_emit ( s, machine_op::XOR, width, result, machine_immediate ( width * 8 - 1, width ) );

		return;

	}

	bool counting = one.op == ir_op::COUNT_ONES;

	select_emit ( s, machine_op::COPY, width, result, source );

	if ( !counting )
		select_emit ( s, machine_op::BSWAP, width, result, machine_operand ( ) );

	if ( one.op == ir_op::REVERSE_BYTES )
		return;

	const uint64_t masks [ 3 ] = { 0x5555555555555555ull, 0x3333333333333333ull, 0x0F0F0F0F0F0F0F0Full };
	int32_t mask = machine_new_register ( *s.into, false );

	for ( int32_t i = 0; i < 3; i++ ) {

		int32_t shift = 1 << i;

		select_emit ( s, machine_op::MOV, width, machine_register ( mask, width ), machine_immediate ( static_cast < int64_t > ( width == 8 ? masks [ i ] : masks [ i ] >> 32 ), width ) );

		int32_t high = select_masked ( s, made, mask, shift, width );
		int32_t low = select_masked ( s, made, mask, 0, width );

		if ( !counting )
			select_emit ( s, machine_op::SHL, width, machine_register ( low, width ), machine_immediate ( shift, 1 ) );

		select_emit ( s, machine_op::ADD, width, machine_register ( low, width ), machine_register ( high, width ) );
		select_emit ( s, machine_op::COPY, width, result, machine_register ( low, width ) );

	}

	if ( !counting )
		return;

	select_emit ( s, machine_op::MOV, width, machine_register ( mask, width ), machine_immediate ( width == 8 ? 0x0101010101010101ll : 0x01010101ll, width ) );
	select_emit ( s, machine_op::IMUL, width, result, machine_register ( mask, width ) );
	select_emit ( s, machine_op::SHR, width, result, machine_immediate ( width * 8 - 8, 1 ) );

}

void code::select_unwind ( select_state& s, machine_instruction& from, int32_t block ) {

	from.unwind = s.first_block [ block ];

	while ( s.from->pads [ ++from.pad ].block != block )
		;

}

code::machine_op code::select_real_op ( ir_op op, bool single ) {

	switch ( op ) {

		case ir_op::FADD: return single ? machine_op::ADDSS : machine_op::ADDSD;
		case ir_op::FSUB: return single ? machine_op::SUBSS : machine_op::SUBSD;
		case ir_op::FMUL: return single ? machine_op::MULSS : machine_op::MULSD;
		case ir_op::FDIV: return single ? machine_op::DIVSS : machine_op::DIVSD;
		case ir_op::FLEAST: return single ? machine_op::MINSS : machine_op::MINSD;
		default: return single ? machine_op::MAXSS : machine_op::MAXSD;

	}

}

void code::select_lanes ( select_state& s, int32_t value ) {

	const ir_instruction& one = s.from->values [ value ];
	int32_t form = static_cast < int32_t > ( one.number );
	bool both = ( form & IR_LANES_BOTH ) != 0;
	int32_t source = both ? one.b : one.a;
	int32_t made = select_vreg ( s, value );
	uint8_t size = select_size ( one.type );
	machine_operand given;

	if ( source >= 0 )
		given = machine_register ( select_register ( s, source ), select_size ( s.from->values [ source ].type ) );

	if ( both || form == 0 )
		select_emit ( s, machine_op::COPY, 16, machine_register ( made, 16 ), machine_register ( select_register ( s, one.a ), 16 ) );

	if ( form == 0 )
		return;

	if ( one.type == ir_type::I64 || ( source >= 0 && s.from->values [ source ].type == ir_type::I64 ) )
		form |= IR_LANES_WIDE;

	machine_instruction& packed = select_emit ( s, machine_op::LANES, size, machine_register ( made, size ), given );

	packed.target = form;
	packed.condition = static_cast < uint8_t > ( one.number >> IR_LANES_BYTE_AT );

}

int64_t code::select_most_moved ( const select_state& s ) {

	return s.module->optimize ? SELECT_MOST_MOVED_WIDE : SELECT_MOST_MOVED;

}

uint8_t code::select_chunk ( const select_state& s, int64_t left ) {

	if ( left >= 16 && s.module->optimize )
		return 16;

	return left >= 8 ? 8 : left >= 4 ? 4 : left >= 2 ? 2 : 1;

}

void code::select_copy_memory ( select_state& s, const ir_instruction& one ) {

	int64_t size = one.number;

	if ( size <= select_most_moved ( s ) ) {

		machine_operand to = select_memory ( s, one.a, 8 );
		machine_operand from = select_memory ( s, one.b, 8 );
		int64_t done = 0;

		while ( done < size ) {

			int64_t left = size - done;
			uint8_t chunk = select_chunk ( s, left );
			int32_t data = machine_new_register ( *s.into, chunk == 16 ? MACHINE_LANES : MACHINE_GENERAL );
			machine_operand source = from;
			machine_operand target = to;

			source.value += done;
			source.size = chunk;
			target.value += done;
			target.size = chunk;

			machine_op move = chunk == 16 ? machine_op::MOVUPS : machine_op::MOV;

			if ( chunk < 4 )
				select_emit ( s, machine_op::MOVZX, 4, machine_register ( data, 4 ), source );
			else
				select_emit ( s, move, chunk, machine_register ( data, chunk ), source );

			select_emit ( s, move, chunk, target, machine_register ( data, chunk ) );
			done += chunk;

		}

		return;

	}

	int32_t to = select_register ( s, one.a );
	int32_t from = select_register ( s, one.b );

	select_emit ( s, machine_op::COPY, 8, machine_register ( MACHINE_RDI, 8 ), machine_register ( to, 8 ) );
	select_emit ( s, machine_op::COPY, 8, machine_register ( MACHINE_RSI, 8 ), machine_register ( from, 8 ) );
	select_emit ( s, machine_op::MOV, 8, machine_register ( MACHINE_RCX, 8 ), machine_immediate ( size, 8 ) );

	machine_instruction& made = select_emit ( s, machine_op::REP_MOVSB, 8, machine_operand ( ), machine_operand ( ) );

	made.reads = ( 1u << MACHINE_RDI ) | ( 1u << MACHINE_RSI ) | ( 1u << MACHINE_RCX );
	made.clobbers = made.reads;

}

void code::select_zero_memory ( select_state& s, const ir_instruction& one ) {

	int64_t size = one.number;

	if ( size <= select_most_moved ( s ) ) {

		machine_operand to = select_memory ( s, one.a, 8 );
		int32_t zeros [ 2 ] = { -1, -1 };
		int64_t done = 0;

		while ( done < size ) {

			int64_t left = size - done;
			uint8_t chunk = select_chunk ( s, left );
			bool wide = chunk == 16;
			int32_t& zero = zeros [ wide ? 1 : 0 ];
			machine_operand target = to;

			if ( zero < 0 ) {

				uint8_t whole = wide ? 16 : 4;

				zero = machine_new_register ( *s.into, wide ? MACHINE_LANES : MACHINE_GENERAL );
				select_emit ( s, wide ? machine_op::XORPS : machine_op::XOR, whole, machine_register ( zero, whole ), machine_register ( zero, whole ) );

			}

			target.value += done;
			target.size = chunk;
			select_emit ( s, wide ? machine_op::MOVUPS : machine_op::MOV, chunk, target, machine_register ( zero, chunk ) );
			done += chunk;

		}

		return;

	}

	int32_t to = select_register ( s, one.a );

	select_emit ( s, machine_op::COPY, 8, machine_register ( MACHINE_RDI, 8 ), machine_register ( to, 8 ) );
	select_emit ( s, machine_op::XOR, 4, machine_register ( MACHINE_RAX, 4 ), machine_register ( MACHINE_RAX, 4 ) );
	select_emit ( s, machine_op::MOV, 8, machine_register ( MACHINE_RCX, 8 ), machine_immediate ( size, 8 ) );

	machine_instruction& made = select_emit ( s, machine_op::REP_STOSB, 8, machine_operand ( ), machine_operand ( ) );

	made.reads = ( 1u << MACHINE_RDI ) | ( 1u << MACHINE_RAX ) | ( 1u << MACHINE_RCX );
	made.clobbers = ( 1u << MACHINE_RDI ) | ( 1u << MACHINE_RCX );

}

bool code::select_is_scale ( const ir_function& from, const ir_instruction& one ) {

	if ( one.op != ir_op::MUL || one.type != ir_type::I64 || from.values [ one.b ].op != ir_op::CONSTANT )
		return false;

	int64_t factor = from.values [ one.b ].number;

	return factor == 1 || factor == 2 || factor == 4 || factor == 8;

}

bool code::select_is_offset ( const ir_instruction& one ) {

	return one.op == ir_op::CONSTANT && machine_fits_32 ( one.number );

}

void code::select_addresses ( select_state& s ) {

	const ir_function& from = *s.from;
	stock::list < int32_t > wanted = s.uses;
	stock::list < uint8_t > far;

	auto take = [ & ] ( int32_t address, const ir_instruction& user ) {

		wanted [ address ]--;

		if ( from.values [ address ].block != user.block )
			far [ address ] = 1;

	};

	far.fill ( from.values.count ( ), 0 );

	for ( const ir_block& block : from.blocks ) {

		for ( int32_t at : block.code ) {

			const ir_instruction& one = from.values [ at ];
			bool moves = ( one.op == ir_op::COPY_MEMORY || one.op == ir_op::ZERO_MEMORY ) && one.number <= select_most_moved ( s );

			if ( moves || one.op == ir_op::LOAD || one.op == ir_op::STORE )
				take ( one.a, one );

			if ( moves && one.op == ir_op::COPY_MEMORY )
				take ( one.b, one );

		}

	}

	for ( int32_t v = 0; v < from.values.count ( ); v++ ) {

		const ir_instruction& one = from.values [ v ];

		if ( one.op != ir_op::ADD || one.type != ir_type::I64 || one.block < 0 )
			continue;

		if ( wanted [ v ] == 0 && ( !far [ v ] || select_is_offset ( from.values [ one.b ] ) ) )
			select_fold_address ( s, wanted, v, 0, false, far [ v ] );
		else if ( select_is_scale ( from, from.values [ one.b ] ) && s.uses [ one.b ] == 1 )
			s.folded [ one.b ] = 1;

	}

}

void code::select_fold_address ( select_state& s, stock::list < int32_t >& wanted, int32_t address, int64_t offset, bool indexed, bool far ) {

	const ir_function& from = *s.from;
	const ir_instruction& one = from.values [ address ];
	const ir_instruction& left = from.values [ one.a ];

	s.folded [ address ] = 1;

	if ( select_is_scale ( from, from.values [ one.b ] ) && --wanted [ one.b ] == 0 )
		s.folded [ one.b ] = 1;

	if ( select_is_offset ( from.values [ one.b ] ) )
		offset += from.values [ one.b ].number;
	else
		indexed = true;

	if ( left.op != ir_op::ADD || s.uses [ one.a ] != 1 )
		return;

	if ( select_is_offset ( from.values [ left.b ] ) ) {

		const ir_instruction& base = from.values [ left.a ];

		if ( machine_fits_32 ( offset + from.values [ left.b ].number ) && !( indexed && ( select_is_place ( base.op ) || base.op == ir_op::SYMBOL ) ) )
			select_fold_address ( s, wanted, one.a, offset, indexed, far );

	} else if ( !indexed && !far ) {

		select_fold_address ( s, wanted, one.a, offset, false, false );

	}

}

int32_t code::select_from_memory ( const ir_function& from, const ir_instruction& one ) {

	bool sums = one.op == ir_op::ADD || one.op == ir_op::SUB || one.op == ir_op::MUL || one.op == ir_op::AND || one.op == ir_op::OR || one.op == ir_op::XOR;

	if ( one.op == ir_op::EXTEND_S || one.op == ir_op::EXTEND_U )
		return one.a;

	if ( one.op == ir_op::FLT || one.op == ir_op::FLE )
		return one.a;

	if ( ( one.op >= ir_op::FADD && one.op <= ir_op::FMOST ) || ( one.op >= ir_op::FEQ && one.op <= ir_op::FGE ) )
		return one.b;

	if ( ( sums || one.op == ir_op::INT_TO_FLOAT_S ) && select_size ( from.values [ one.a ].type ) < 4 )
		return -1;

	if ( one.op == ir_op::INT_TO_FLOAT_S )
		return one.a;

	if ( one.op >= ir_op::EQ && one.op <= ir_op::GE_U ) {

		const ir_instruction& right = from.values [ one.b ];

		return right.op == ir_op::CONSTANT && ( right.type != ir_type::I64 || machine_fits_32 ( right.number ) ) ? one.a : one.b;

	}

	return sums ? one.b : -1;

}

code::machine_op code::select_sum ( ir_op op ) {

	switch ( op ) {

		case ir_op::ADD: return machine_op::ADD;
		case ir_op::SUB: return machine_op::SUB;
		case ir_op::AND: return machine_op::AND;
		case ir_op::OR: return machine_op::OR;
		case ir_op::XOR: return machine_op::XOR;
		default: return machine_op::NOP;

	}

}

int32_t code::select_changed ( const select_state& s, const ir_instruction& store ) {

	const ir_function& from = *s.from;

	if ( store.op != ir_op::STORE || ( store.flags & IR_VOLATILE ) )
		return -1;

	const ir_instruction& made = from.values [ store.b ];

	if ( select_sum ( made.op ) == machine_op::NOP || select_size ( made.type ) < 4 || s.uses [ store.b ] != 1 || made.block != store.block )
		return -1;

	auto reads = [ & ] ( int32_t value ) { return from.values [ value ].op == ir_op::LOAD && from.values [ value ].a == store.a; };

	if ( reads ( made.a ) && !s.folded [ made.b ] )
		return made.a;

	return reads ( made.b ) && made.op != ir_op::SUB ? made.b : -1;

}

void code::select_loads ( select_state& s ) {

	const ir_function& from = *s.from;
	stock::list < int32_t > read_after;
	int32_t writes = 0;

	read_after.fill ( from.values.count ( ), -1 );

	for ( const ir_block& block : from.blocks ) {

		writes++;

		for ( int32_t at : block.code ) {

			const ir_instruction& one = from.values [ at ];

			if ( one.op == ir_op::LOAD ) {

				if ( ( one.flags & IR_VOLATILE ) == 0 && one.type != ir_type::V128 && s.uses [ at ] == 1 )
					read_after [ at ] = writes;

				continue;

			}

			bool compares = ( one.op == ir_op::BRANCH || one.op == ir_op::SELECT ) && s.folded [ one.a ];

			int32_t changed = select_changed ( s, one );

			if ( changed >= 0 && read_after [ changed ] == writes ) {

				s.folded [ one.b ] = 1;
				s.folded [ changed ] = 1;

			}

			if ( !s.folded [ at ] || compares ) {

				int32_t read = select_from_memory ( from, compares ? from.values [ one.a ] : one );

				if ( read >= 0 && read_after [ read ] == writes )
					s.folded [ read ] = 1;

			}

			if ( ir_has_effect ( one.op ) && !ir_is_terminator ( one.op ) )
				writes++;

		}

	}

}

bool code::select_is_compare_folded ( select_state& s, int32_t branch_value ) {

	const ir_instruction& branch = s.from->values [ branch_value ];

	if ( branch.a < 0 )
		return false;

	const ir_instruction& condition = s.from->values [ branch.a ];

	return ir_is_compare ( condition.op ) && condition.block == branch.block && s.uses [ branch.a ] == 1;

}

void code::select_instruction ( select_state& s, int32_t value ) {

	const ir_instruction& one = s.from->values [ value ];
	uint8_t size = select_size ( one.type );

	if ( s.folded [ value ] )
		return;

	switch ( one.op ) {

		case ir_op::NOP:
		case ir_op::PHI:
		case ir_op::CONSTANT:
		case ir_op::SYMBOL:
		case ir_op::PARAMETER:
		case ir_op::SLOT:
		case ir_op::INCOMING:
		case ir_op::OUTGOING:

			return;

		case ir_op::COPY: {

			int32_t made = select_vreg ( s, value );

			select_emit ( s, machine_op::COPY, select_float ( one.type ) ? 16 : 8, machine_register ( made, select_float ( one.type ) ? 16 : 8 ), machine_register ( select_register ( s, one.a ), select_float ( one.type ) ? 16 : 8 ) );

			return;

		}

		case ir_op::LOAD: {

			int32_t made = select_vreg ( s, value );
			machine_operand from = select_memory ( s, one.a, size );

			if ( select_float ( one.type ) )
				select_emit ( s, select_move ( one.type ), size, machine_register ( made, size ), from );
			else if ( size < 4 )
				select_emit ( s, machine_op::MOVZX, 4, machine_register ( made, 4 ), from );
			else
				select_emit ( s, machine_op::MOV, size, machine_register ( made, size ), from );

			return;

		}

		case ir_op::STORE: {

			const ir_instruction& stored = s.from->values [ one.b ];
			uint8_t stored_size = select_size ( stored.type );
			machine_operand to = select_memory ( s, one.a, stored_size );

			if ( s.folded [ one.b ] ) {

				bool first = s.folded [ stored.a ] && s.from->values [ stored.a ].op == ir_op::LOAD;

				select_emit ( s, select_sum ( stored.op ), stored_size, to, select_operand ( s, first ? stored.b : stored.a, true ) );

				return;

			}

			if ( stored.op == ir_op::CONSTANT && stored_size <= 8 ) {

				int64_t bits = stored_size == 8 ? stored.number : static_cast < int64_t > ( static_cast < int32_t > ( stored.number ) );

				if ( stored_size < 8 || machine_fits_32 ( bits ) ) {

					select_emit ( s, machine_op::MOV, stored_size, to, machine_immediate ( bits, stored_size ) );

					return;

				}

			}

			int32_t source = select_register ( s, one.b );

			select_emit ( s, select_float ( stored.type ) ? select_move ( stored.type ) : machine_op::MOV, stored_size, to, machine_register ( source, stored_size ) );

			return;

		}

		case ir_op::COPY_MEMORY:

			select_copy_memory ( s, one );

			return;

		case ir_op::ZERO_MEMORY:

			select_zero_memory ( s, one );

			return;

		case ir_op::ADD:
		case ir_op::SUB:
		case ir_op::AND:
		case ir_op::OR:
		case ir_op::XOR:
		case ir_op::MUL: {

			int32_t made = select_vreg ( s, value );
			uint8_t width = size < 4 ? 4 : size;

			if ( one.op == ir_op::ADD ) {

				const ir_instruction& left = s.from->values [ one.a ];
				const ir_instruction& right = s.from->values [ one.b ];

				if ( ( select_is_place ( left.op ) || left.op == ir_op::SYMBOL ) && select_is_offset ( right ) && s.module->optimize ) {

					select_emit ( s, machine_op::LEA, 8, machine_register ( made, 8 ), select_memory ( s, value, 8 ) );

					return;

				}

				bool scaled = s.folded [ one.b ] && select_is_scale ( *s.from, right );

				if ( right.op != ir_op::CONSTANT ? scaled || !s.folded [ one.b ] : machine_fits_32 ( width == 8 ? right.number : static_cast < int32_t > ( right.number ) ) ) {

					machine_operand address = machine_memory ( select_register ( s, one.a ), 0, width );

					if ( right.op == ir_op::CONSTANT ) {

						address.value = width == 8 ? right.number : static_cast < int32_t > ( right.number );

					} else {

						address.index = select_register ( s, scaled ? right.a : one.b );
						address.scale = scaled ? static_cast < uint8_t > ( s.from->values [ right.b ].number ) : 1;

					}

					select_emit ( s, machine_op::LEA, width, machine_register ( made, width ), address );

					return;

				}

			}

			if ( one.op == ir_op::MUL && s.from->values [ one.b ].op == ir_op::CONSTANT && s.module->optimize && stock::bit_count ( static_cast < uint64_t > ( s.from->values [ one.b ].number ) ) == 1 ) {

				int32_t left = select_register ( s, one.a );

				select_emit ( s, machine_op::COPY, width, machine_register ( made, width ), machine_register ( left, width ) );
				select_emit ( s, machine_op::SHL, width, machine_register ( made, width ), machine_immediate ( stock::trailing_zeros ( static_cast < uint64_t > ( s.from->values [ one.b ].number ) ) & ( width * 8 - 1 ), 1 ) );

				return;

			}

			if ( one.op == ir_op::MUL && s.from->values [ one.b ].op == ir_op::CONSTANT && machine_fits_32 ( width == 8 ? s.from->values [ one.b ].number : static_cast < int32_t > ( s.from->values [ one.b ].number ) ) ) {

				machine_instruction& multiply = select_emit ( s, machine_op::IMUL3, width, machine_register ( made, width ), machine_register ( select_register ( s, one.a ), width ) );

				multiply.target = static_cast < int32_t > ( width == 8 ? s.from->values [ one.b ].number : static_cast < int32_t > ( s.from->values [ one.b ].number ) );

				return;

			}

			machine_op op = one.op == ir_op::MUL ? machine_op::IMUL : select_sum ( one.op );
			int32_t left = select_register ( s, one.a );
			machine_operand right = select_operand ( s, one.b, op != machine_op::IMUL );

			right.size = width;
			select_emit ( s, machine_op::COPY, width, machine_register ( made, width ), machine_register ( left, width ) );
			select_emit ( s, op, width, machine_register ( made, width ), right );

			return;

		}

		case ir_op::DIV_S:
		case ir_op::DIV_U:
		case ir_op::REM_S:
		case ir_op::REM_U: {

			int32_t made = select_vreg ( s, value );

			if ( dividing_run ( s, one, made ) )
				return;

			uint8_t width = size < 4 ? 4 : size;
			bool is_signed = one.op == ir_op::DIV_S || one.op == ir_op::REM_S;
			int32_t left = select_register ( s, one.a );
			int32_t right = select_register ( s, one.b );

			select_emit ( s, machine_op::COPY, width, machine_register ( MACHINE_RAX, width ), machine_register ( left, width ) );

			if ( is_signed )
				select_emit ( s, machine_op::EXTEND_AX, width, machine_register ( MACHINE_RDX, width ), machine_operand ( ) ).reads = 1u << MACHINE_RAX;
			else
				select_emit ( s, machine_op::XOR, 4, machine_register ( MACHINE_RDX, 4 ), machine_register ( MACHINE_RDX, 4 ) );

			machine_instruction& divide = select_emit ( s, is_signed ? machine_op::IDIV : machine_op::DIV, width, machine_register ( right, width ), machine_operand ( ) );

			divide.reads = ( 1u << MACHINE_RAX ) | ( 1u << MACHINE_RDX );
			divide.clobbers = ( 1u << MACHINE_RAX ) | ( 1u << MACHINE_RDX );

			bool quotient = one.op == ir_op::DIV_S || one.op == ir_op::DIV_U;

			select_emit ( s, machine_op::COPY, width, machine_register ( made, width ), machine_register ( quotient ? MACHINE_RAX : MACHINE_RDX, width ) );

			return;

		}

		case ir_op::SHL:
		case ir_op::SHR_U:
		case ir_op::SHR_S: {

			int32_t made = select_vreg ( s, value );
			uint8_t width = size < 4 ? 4 : size;
			machine_op op = one.op == ir_op::SHL ? machine_op::SHL : one.op == ir_op::SHR_U ? machine_op::SHR : machine_op::SAR;
			const ir_instruction& count = s.from->values [ one.b ];
			int32_t left = select_register ( s, one.a );

			if ( count.op == ir_op::CONSTANT ) {

				select_emit ( s, machine_op::COPY, width, machine_register ( made, width ), machine_register ( left, width ) );
				select_emit ( s, op, width, machine_register ( made, width ), machine_immediate ( count.number & ( width * 8 - 1 ), 1 ) );

				return;

			}

			int32_t amount = select_register ( s, one.b );

			select_emit ( s, machine_op::COPY, 8, machine_register ( MACHINE_RCX, 8 ), machine_register ( amount, 8 ) );
			select_emit ( s, machine_op::COPY, width, machine_register ( made, width ), machine_register ( left, width ) );
			select_emit ( s, op, width, machine_register ( made, width ), machine_register ( MACHINE_RCX, 1 ) ).reads = 1u << MACHINE_RCX;

			return;

		}

		case ir_op::NEG:
		case ir_op::NOT: {

			int32_t made = select_vreg ( s, value );
			uint8_t width = size < 4 ? 4 : size;
			int32_t left = select_register ( s, one.a );

			select_emit ( s, machine_op::COPY, width, machine_register ( made, width ), machine_register ( left, width ) );
			select_emit ( s, one.op == ir_op::NEG ? machine_op::NEG : machine_op::NOT, width, machine_register ( made, width ), machine_operand ( ) );

			return;

		}

		case ir_op::FADD:
		case ir_op::FSUB:
		case ir_op::FMUL:
		case ir_op::FDIV:
		case ir_op::FLEAST:
		case ir_op::FMOST: {


			int32_t made = select_vreg ( s, value );
			int32_t left = select_register ( s, one.a );
			machine_operand right = select_operand ( s, one.b, false );

			select_emit ( s, machine_op::COPY, 16, machine_register ( made, 16 ), machine_register ( left, 16 ) );
			select_emit ( s, select_real_op ( one.op, one.type == ir_type::F32 ), size, machine_register ( made, size ), right );

			return;

		}

		case ir_op::LANES:

			select_lanes ( s, value );

			return;

		case ir_op::FNEG: {

			int32_t made = select_vreg ( s, value );
			uint8_t mask [ 16 ];

			for ( int32_t i = 0; i < 16; i++ )
				mask [ i ] = 0;

			if ( one.type == ir_type::F32 )
				for ( int32_t i = 0; i < 4; i++ )
					mask [ i * 4 + 3 ] = 0x80;
			else
				for ( int32_t i = 0; i < 2; i++ )
					mask [ i * 8 + 7 ] = 0x80;

			select_emit ( s, machine_op::COPY, 16, machine_register ( made, 16 ), machine_register ( select_register ( s, one.a ), 16 ) );
			select_emit ( s, machine_op::XORPS, 16, machine_register ( made, 16 ), machine_symbol_memory ( select_constant_symbol ( s, mask, 16, 16 ), 0, 16 ) );

			return;

		}

		case ir_op::FSQRT: {

			int32_t made = select_vreg ( s, value );

			select_emit ( s, one.type == ir_type::F32 ? machine_op::SQRTSS : machine_op::SQRTSD, size, machine_register ( made, size ), machine_register ( select_register ( s, one.a ), size ) );

			return;

		}

		case ir_op::EQ:
		case ir_op::NE:
		case ir_op::LT_S:
		case ir_op::LE_S:
		case ir_op::GT_S:
		case ir_op::GE_S:
		case ir_op::LT_U:
		case ir_op::LE_U:
		case ir_op::GT_U:
		case ir_op::GE_U:
		case ir_op::FEQ:
		case ir_op::FNE:
		case ir_op::FLT:
		case ir_op::FLE:
		case ir_op::FGT:
		case ir_op::FGE:

			select_compare ( s, one, -1, -1, select_vreg ( s, value ) );

			return;

		case ir_op::EXTEND_S:
		case ir_op::EXTEND_U: {

			int32_t made = select_vreg ( s, value );
			machine_operand source = select_operand ( s, one.a, false );

			if ( size == source.size && source.kind == machine_kind::REGISTER && s.module->optimize )
				select_emit ( s, machine_op::COPY, 4, machine_register ( made, 4 ), machine_register ( source.reg, 4 ) );
			else if ( one.op == ir_op::EXTEND_U && source.size == 4 )
				select_emit ( s, machine_op::MOV, 4, machine_register ( made, 4 ), source );
			else if ( one.op == ir_op::EXTEND_U )
				select_emit ( s, machine_op::MOVZX, 4, machine_register ( made, 4 ), source );
			else
				select_emit ( s, machine_op::MOVSX, size < 4 ? 4 : size, machine_register ( made, size < 4 ? 4 : size ), source );

			return;

		}

		case ir_op::TRUNCATE:
		case ir_op::BITS: {

			int32_t made = select_vreg ( s, value );
			int32_t source = select_register ( s, one.a );
			bool to_float = select_float ( one.type );
			bool from_float = select_float ( s.from->values [ one.a ].type );

			if ( to_float != from_float )
				select_emit ( s, machine_op::MOVD, size, machine_register ( made, size ), machine_register ( source, size ) );
			else
				select_emit ( s, machine_op::COPY, to_float ? 16 : 8, machine_register ( made, to_float ? 16 : 8 ), machine_register ( source, to_float ? 16 : 8 ) );

			return;

		}

		case ir_op::INT_TO_FLOAT_S: {

			int32_t made = select_vreg ( s, value );
			machine_operand source = select_operand ( s, one.a, false );

			source.size = source.size < 4 ? 4 : source.size;
			select_emit ( s, machine_op::XORPS, 16, machine_register ( made, 16 ), machine_register ( made, 16 ) );
			select_emit ( s, one.type == ir_type::F32 ? machine_op::CVTSI2SS : machine_op::CVTSI2SD, size, machine_register ( made, size ), source );

			return;

		}

		case ir_op::INT_TO_FLOAT_U: {

			int32_t made = select_vreg ( s, value );
			int32_t source = select_register ( s, one.a );
			machine_op convert = one.type == ir_type::F32 ? machine_op::CVTSI2SS : machine_op::CVTSI2SD;
			machine_op add = one.type == ir_type::F32 ? machine_op::ADDSS : machine_op::ADDSD;
			int32_t big = select_split ( s );
			int32_t done = select_split ( s );
			int32_t half = machine_new_register ( *s.into, false );
			int32_t low = machine_new_register ( *s.into, false );

			select_emit ( s, machine_op::XORPS, 16, machine_register ( made, 16 ), machine_register ( made, 16 ) );
			select_emit ( s, machine_op::TEST, 8, machine_register ( source, 8 ), machine_register ( source, 8 ) );
			select_emit ( s, machine_op::JCC, 8, machine_operand ( ), machine_operand ( ) ).condition = MACHINE_CC_S;
			s.into->blocks [ s.current ].code.back ( ).target = big;
			select_emit ( s, convert, size, machine_register ( made, size ), machine_register ( source, 8 ) );
			select_emit ( s, machine_op::JMP, 8, machine_operand ( ), machine_operand ( ) ).target = done;
			s.current = big;
			select_emit ( s, machine_op::COPY, 8, machine_register ( half, 8 ), machine_register ( source, 8 ) );
			select_emit ( s, machine_op::SHR, 8, machine_register ( half, 8 ), machine_immediate ( 1, 1 ) );
			select_emit ( s, machine_op::COPY, 8, machine_register ( low, 8 ), machine_register ( source, 8 ) );
			select_emit ( s, machine_op::AND, 8, machine_register ( low, 8 ), machine_immediate ( 1, 8 ) );
			select_emit ( s, machine_op::OR, 8, machine_register ( half, 8 ), machine_register ( low, 8 ) );
			select_emit ( s, convert, size, machine_register ( made, size ), machine_register ( half, 8 ) );
			select_emit ( s, add, size, machine_register ( made, size ), machine_register ( made, size ) );
			select_emit ( s, machine_op::JMP, 8, machine_operand ( ), machine_operand ( ) ).target = done;
			s.current = done;

			return;

		}

		case ir_op::FLOAT_TO_INT_S: {

			int32_t made = select_vreg ( s, value );
			ir_type from_type = s.from->values [ one.a ].type;

			select_emit ( s, from_type == ir_type::F32 ? machine_op::CVTTSS2SI : machine_op::CVTTSD2SI, size < 4 ? 4 : size, machine_register ( made, size < 4 ? 4 : size ), machine_register ( select_register ( s, one.a ), select_size ( from_type ) ) );

			return;

		}

		case ir_op::FLOAT_TO_INT_U: {

			int32_t made = select_vreg ( s, value );
			ir_type from_type = s.from->values [ one.a ].type;
			bool single = from_type == ir_type::F32;
			uint8_t from_size = select_size ( from_type );
			int32_t source = select_register ( s, one.a );
			uint8_t limit [ 8 ];
			uint32_t single_bits = 0x5F000000u;
			uint64_t double_bits = 0x43E0000000000000ull;

			stock::bytes_copy ( limit, single ? static_cast < const void* > ( &single_bits ) : static_cast < const void* > ( &double_bits ), from_size );

			int32_t threshold = select_constant_symbol ( s, limit, from_size, from_size );
			int32_t big = select_split ( s );
			int32_t done = select_split ( s );
			int32_t moved = machine_new_register ( *s.into, true );
			int32_t top = machine_new_register ( *s.into, false );

			select_emit ( s, single ? machine_op::UCOMISS : machine_op::UCOMISD, from_size, machine_register ( source, from_size ), machine_symbol_memory ( threshold, 0, from_size ) );
			select_emit ( s, machine_op::JCC, 8, machine_operand ( ), machine_operand ( ) ).condition = MACHINE_CC_AE;
			s.into->blocks [ s.current ].code.back ( ).target = big;
			select_emit ( s, single ? machine_op::CVTTSS2SI : machine_op::CVTTSD2SI, 8, machine_register ( made, 8 ), machine_register ( source, from_size ) );
			select_emit ( s, machine_op::JMP, 8, machine_operand ( ), machine_operand ( ) ).target = done;
			s.current = big;
			select_emit ( s, machine_op::COPY, 16, machine_register ( moved, 16 ), machine_register ( source, 16 ) );
			select_emit ( s, single ? machine_op::SUBSS : machine_op::SUBSD, from_size, machine_register ( moved, from_size ), machine_symbol_memory ( threshold, 0, from_size ) );
			select_emit ( s, single ? machine_op::CVTTSS2SI : machine_op::CVTTSD2SI, 8, machine_register ( made, 8 ), machine_register ( moved, from_size ) );
			select_emit ( s, machine_op::MOV, 8, machine_register ( top, 8 ), machine_immediate ( static_cast < int64_t > ( 0x8000000000000000ull ), 8 ) );
			select_emit ( s, machine_op::XOR, 8, machine_register ( made, 8 ), machine_register ( top, 8 ) );
			select_emit ( s, machine_op::JMP, 8, machine_operand ( ), machine_operand ( ) ).target = done;
			s.current = done;

			return;

		}

		case ir_op::FLOAT_WIDEN:
		case ir_op::FLOAT_NARROW: {

			int32_t made = select_vreg ( s, value );

			select_emit ( s, one.op == ir_op::FLOAT_WIDEN ? machine_op::CVTSS2SD : machine_op::CVTSD2SS, size, machine_register ( made, size ), machine_register ( select_register ( s, one.a ), one.op == ir_op::FLOAT_WIDEN ? 4 : 8 ) );

			return;

		}

		case ir_op::SELECT: {

			int32_t made = select_vreg ( s, value );

			if ( select_float ( one.type ) ) {

				int32_t condition = select_register ( s, one.a );
				int32_t pick = select_split ( s );
				int32_t done = select_split ( s );

				select_emit ( s, machine_op::COPY, 16, machine_register ( made, 16 ), machine_register ( select_register ( s, one.c ), 16 ) );
				select_emit ( s, machine_op::TEST, 1, machine_register ( condition, 1 ), machine_register ( condition, 1 ) );
				select_emit ( s, machine_op::JCC, 8, machine_operand ( ), machine_operand ( ) ).condition = MACHINE_CC_E;
				s.into->blocks [ s.current ].code.back ( ).target = done;
				select_emit ( s, machine_op::JMP, 8, machine_operand ( ), machine_operand ( ) ).target = pick;
				s.current = pick;
				select_emit ( s, machine_op::COPY, 16, machine_register ( made, 16 ), machine_register ( select_register ( s, one.b ), 16 ) );
				select_emit ( s, machine_op::JMP, 8, machine_operand ( ), machine_operand ( ) ).target = done;
				s.current = done;

				return;

			}

			uint8_t width = size < 4 ? 4 : size;
			int32_t yes = select_register ( s, one.b );
			int32_t no = select_register ( s, one.c );

			uint8_t when = MACHINE_CC_NE;

			if ( s.folded [ one.a ] ) {

				select_emit ( s, machine_op::COPY, width, machine_register ( made, width ), machine_register ( no, width ) );
				when = select_flags ( s, s.from->values [ one.a ] );

			} else {

				int32_t condition = select_register ( s, one.a );

				select_emit ( s, machine_op::COPY, width, machine_register ( made, width ), machine_register ( no, width ) );
				select_emit ( s, machine_op::TEST, 1, machine_register ( condition, 1 ), machine_register ( condition, 1 ) );

			}

			select_emit ( s, machine_op::CMOV, width, machine_register ( made, width ), machine_register ( yes, width ) ).condition = when;

			return;

		}

		case ir_op::CALL:

			select_call ( s, value );

			return;

		case ir_op::RETURN: {

			s.terminator [ one.block ] = s.into->blocks [ s.current ].code.count ( );

			uint32_t reads = 0;

			if ( one.flags & IR_WIDE ) {

				select_wide ( s, one.flags, one.a, true, reads );

			} else if ( one.a >= 0 ) {

				ir_type type = s.from->values [ one.a ].type;
				int32_t source = select_register ( s, one.a );

				s.terminator [ one.block ] = s.into->blocks [ s.current ].code.count ( );

				if ( select_float ( type ) ) {

					select_emit ( s, machine_op::COPY, 16, machine_register ( MACHINE_XMM0, 16 ), machine_register ( source, 16 ) );
					reads = 1u << MACHINE_XMM0;

				} else {

					select_emit ( s, machine_op::COPY, 8, machine_register ( MACHINE_RAX, 8 ), machine_register ( source, 8 ) );
					reads = 1u << MACHINE_RAX;

				}

			}

			select_emit ( s, machine_op::RET, 8, machine_operand ( ), machine_operand ( ) ).reads = reads;

			return;

		}

		case ir_op::ATOMIC_CAS: {

			int32_t made = select_vreg ( s, value );
			machine_operand to = select_memory ( s, one.a, size );
			int32_t expected = select_register ( s, one.b );
			int32_t desired = select_register ( s, one.c );

			select_emit ( s, machine_op::COPY, 8, machine_register ( MACHINE_RAX, 8 ), machine_register ( expected, 8 ) );

			machine_instruction& exchange = select_emit ( s, machine_op::CMPXCHG, size, machine_register ( desired, size ), to );

			exchange.reads = 1u << MACHINE_RAX;
			exchange.clobbers = 1u << MACHINE_RAX;
			select_emit ( s, machine_op::COPY, 8, machine_register ( made, 8 ), machine_register ( MACHINE_RAX, 8 ) );

			return;

		}

		case ir_op::ATOMIC_SWAP:
		case ir_op::ATOMIC_ADD: {

			int32_t made = select_vreg ( s, value );
			machine_operand to = select_memory ( s, one.a, size );
			int32_t given = select_register ( s, one.b );

			select_emit ( s, machine_op::COPY, 8, machine_register ( made, 8 ), machine_register ( given, 8 ) );
			select_emit ( s, one.op == ir_op::ATOMIC_SWAP ? machine_op::XCHG : machine_op::XADD, size, machine_register ( made, size ), to );

			return;

		}

		case ir_op::PAUSE:

			select_emit ( s, machine_op::PAUSE, 8, machine_operand ( ), machine_operand ( ) );

			return;

		case ir_op::GUARD:

			select_unwind ( s, select_emit ( s, machine_op::NOP, 8, machine_operand ( ), machine_operand ( ) ), static_cast < int32_t > ( one.extra ) );

			return;

		case ir_op::SEGMENT_LOAD:

			select_emit ( s, machine_op::GS_LOAD, size, machine_register ( select_vreg ( s, value ), size < 4 ? 4 : size ), machine_immediate ( one.number, 4 ) );

			return;

		case ir_op::COUNT_LEADING:
		case ir_op::COUNT_TRAILING:
		case ir_op::COUNT_ONES:
		case ir_op::REVERSE_BYTES:
		case ir_op::REVERSE_BITS:

			select_bits ( s, value );

			return;

		case ir_op::MUL_HIGH_S:
		case ir_op::MUL_HIGH_U: {

			int32_t made = select_vreg ( s, value );
			int32_t left = select_register ( s, one.a );
			int32_t right = select_register ( s, one.b );

			select_emit ( s, machine_op::COPY, 8, machine_register ( MACHINE_RAX, 8 ), machine_register ( left, 8 ) );

			machine_instruction& multiply = select_emit ( s, one.op == ir_op::MUL_HIGH_S ? machine_op::IMUL_WIDE : machine_op::MUL_WIDE, 8, machine_register ( right, 8 ), machine_operand ( ) );

			multiply.reads = 1u << MACHINE_RAX;
			multiply.clobbers = ( 1u << MACHINE_RAX ) | ( 1u << MACHINE_RDX );
			select_emit ( s, machine_op::COPY, 8, machine_register ( made, 8 ), machine_register ( MACHINE_RDX, 8 ) );

			return;

		}

		case ir_op::THREAD_ADDRESS: {

			int32_t made = select_vreg ( s, value );
			machine_operand offset = machine_immediate ( 0, 4 );

			offset.symbol = static_cast < int32_t > ( one.number );

			if ( one.extra < 0 ) {

				select_emit ( s, machine_op::FS_LOAD, 8, machine_register ( made, 8 ), machine_immediate ( 0, 4 ) );
				select_emit ( s, machine_op::ADD_SECREL, 8, machine_register ( made, 8 ), offset );

				return;

			}

			int32_t index = machine_new_register ( *s.into, false );
			machine_operand blocks = machine_memory ( made, 0, 8 );

			blocks.index = index;
			blocks.scale = 8;
			select_emit ( s, machine_op::MOV, 4, machine_register ( index, 4 ), machine_symbol_memory ( static_cast < int32_t > ( one.extra ), 0, 4 ) );
			select_emit ( s, machine_op::GS_LOAD, 8, machine_register ( made, 8 ), machine_immediate ( MACHINE_THREAD_BLOCKS, 4 ) );
			select_emit ( s, machine_op::MOV, 8, machine_register ( made, 8 ), blocks );
			select_emit ( s, machine_op::ADD_SECREL, 8, machine_register ( made, 8 ), offset );

			return;

		}

		case ir_op::REST_ADDRESS:

			select_emit ( s, machine_op::LEA, 8, machine_register ( select_vreg ( s, value ), 8 ), s.rest_slot >= 0 ? machine_slot_memory ( s.rest_slot, 0, 8 ) : select_incoming ( 8 * s.from->parameters.count ( ), 8 ) );

			return;

		case ir_op::LISTING:

			select_listing ( s, one );

			return;

		case ir_op::FENCE:

			select_emit ( s, machine_op::MFENCE, 8, machine_operand ( ), machine_operand ( ) );

			return;

		case ir_op::SET_STACK:

			select_emit ( s, machine_op::MOV, 8, machine_register ( MACHINE_RSP, 8 ), machine_register ( one.a >= 0 ? select_register ( s, one.a ) : MACHINE_RBP, 8 ) );

			return;

		case ir_op::TAKE_STACK: {

			machine_operand above = machine_memory ( MACHINE_RSP, 0, 8 );

			above.slot = MACHINE_ABOVE_OUTGOING;
			select_emit ( s, machine_op::SUB, 8, machine_register ( MACHINE_RSP, 8 ), machine_register ( select_register ( s, one.a ), 8 ) );
			select_emit ( s, machine_op::CMP, 8, machine_memory ( MACHINE_RSP, 0, 8 ), machine_register ( MACHINE_RSP, 8 ) );
			select_emit ( s, machine_op::LEA, 8, machine_register ( select_vreg ( s, value ), 8 ), above );

			return;

		}

		case ir_op::TRAP:

			s.terminator [ one.block ] = s.into->blocks [ s.current ].code.count ( );
			select_emit ( s, machine_op::UD2, 8, one.number > 0 ? machine_immediate ( one.number - 1, 4 ) : machine_operand ( ), machine_operand ( ) );

			return;

		case ir_op::JUMP:

			s.terminator [ one.block ] = s.into->blocks [ s.current ].code.count ( );
			select_emit ( s, machine_op::JMP, 8, machine_operand ( ), machine_operand ( ) ).target = s.first_block [ static_cast < int32_t > ( one.number ) ];

			return;

		case ir_op::BRANCH: {

			int32_t yes = s.first_block [ static_cast < int32_t > ( one.number ) ];
			int32_t no = s.first_block [ static_cast < int32_t > ( one.extra ) ];
			const ir_instruction& condition = s.from->values [ one.a ];

			if ( condition.op == ir_op::CONSTANT ) {

				s.terminator [ one.block ] = s.into->blocks [ s.current ].code.count ( );
				select_emit ( s, machine_op::JMP, 8, machine_operand ( ), machine_operand ( ) ).target = condition.number ? yes : no;

				return;

			}

			if ( s.folded [ one.a ] ) {

				s.terminator [ one.block ] = s.into->blocks [ s.current ].code.count ( );
				select_compare ( s, condition, yes, no, -1 );

				return;

			}

			int32_t flag = select_register ( s, one.a );

			s.terminator [ one.block ] = s.into->blocks [ s.current ].code.count ( );
			select_emit ( s, machine_op::TEST, 1, machine_register ( flag, 1 ), machine_register ( flag, 1 ) );
			select_emit ( s, machine_op::JCC, 8, machine_operand ( ), machine_operand ( ) ).condition = MACHINE_CC_NE;
			s.into->blocks [ s.current ].code.back ( ).target = yes;
			select_emit ( s, machine_op::JMP, 8, machine_operand ( ), machine_operand ( ) ).target = no;

			return;

		}

		default:

			return;

	}

}

void code::select_phis ( select_state& s ) {

	const ir_function& from = *s.from;

	for ( int32_t b = 0; b < from.blocks.count ( ); b++ ) {

		if ( !from.blocks [ b ].alive )
			continue;

		stock::list < int32_t > phis;

		for ( int32_t at : from.blocks [ b ].code )
			if ( from.values [ at ].op == ir_op::PHI )
				phis.push ( at );

		if ( phis.empty ( ) )
			continue;

		stock::list < machine_instruction > entry;

		for ( int32_t phi : phis ) {

			bool is_float = select_float ( from.values [ phi ].type );
			int32_t temporary = machine_new_register ( *s.into, select_kind ( from.values [ phi ].type ) );
			int32_t result = select_vreg ( s, phi );

			s.phi_temp [ phi ] = temporary;

			machine_instruction copy;

			copy.op = machine_op::COPY;
			copy.size = is_float ? 16 : 8;
			copy.a = machine_register ( result, copy.size );
			copy.b = machine_register ( temporary, copy.size );
			entry.push ( copy );

		}

		machine_block& target = s.into->blocks [ s.first_block [ b ] ];

		for ( int32_t i = entry.count ( ) - 1; i >= 0; i-- )
			target.code.insert ( 0, entry [ i ] );

		if ( s.last_block [ b ] == s.first_block [ b ] && s.terminator [ b ] >= 0 )
			s.terminator [ b ] += entry.count ( );

		stock::list < int32_t > preds;

		for ( int32_t i = 0; i < from.values [ phis [ 0 ] ].count; i++ )
			preds.push ( from.operands [ from.values [ phis [ 0 ] ].first + i * 2 ] );

		for ( int32_t pred : preds ) {

			int32_t next [ 2 ];
			int32_t count = 0;

			ir_successors ( from, pred, next, count );

			int32_t holder = s.into->blocks.count ( );

			s.into->blocks.emplace ( );
			s.current = holder;

			for ( int32_t phi : phis ) {

				const ir_instruction& one = from.values [ phi ];
				int32_t value = -1;

				for ( int32_t i = 0; i < one.count; i++ )
					if ( from.operands [ one.first + i * 2 ] == pred )
						value = from.operands [ one.first + i * 2 + 1 ];

				if ( value < 0 )
					continue;

				bool is_float = select_float ( one.type );
				int32_t source = select_register ( s, value );

				select_emit ( s, machine_op::COPY, is_float ? 16 : 8, machine_register ( s.phi_temp [ phi ], is_float ? 16 : 8 ), machine_register ( source, is_float ? 16 : 8 ) );

			}

			stock::list < machine_instruction > copies = s.into->blocks [ holder ].code;

			if ( count > 1 ) {

				s.into->blocks [ holder ].code.clear ( );
				s.into->blocks [ holder ].code = copies;
				s.current = holder;
				select_emit ( s, machine_op::JMP, 8, machine_operand ( ), machine_operand ( ) ).target = s.first_block [ b ];

				machine_block& last = s.into->blocks [ s.last_block [ pred ] ];

				for ( machine_instruction& one : last.code ) {

					if ( ( one.op == machine_op::JCC || one.op == machine_op::JMP ) && one.target == s.first_block [ b ] )
						one.target = holder;

					if ( one.unwind == s.first_block [ b ] )
						one.unwind = holder;

				}

				continue;

			}

			s.into->blocks [ holder ].code.clear ( );

			machine_block& last = s.into->blocks [ s.last_block [ pred ] ];
			int32_t at = s.terminator [ pred ] >= 0 ? s.terminator [ pred ] : last.code.count ( );

			for ( int32_t i = 0; i < copies.count ( ); i++ )
				last.code.insert ( at + i, copies [ i ] );

			s.terminator [ pred ] = at + copies.count ( );

		}

	}

}

void code::select_landings ( select_state& s ) {

	stock::list < int32_t > targets;
	int32_t blocks = s.into->blocks.count ( );

	for ( int32_t b = 0; b < blocks; b++ ) {

		for ( machine_instruction& one : s.into->blocks [ b ].code ) {

			if ( one.unwind < 0 )
				continue;

			int32_t known = targets.find ( one.unwind );

			if ( known < 0 ) {

				known = targets.count ( );
				targets.push ( one.unwind );

			}

			one.unwind = blocks + known;

		}

	}

	for ( int32_t target : targets ) {

		s.current = s.into->blocks.count ( );
		s.into->blocks.emplace ( );
		select_emit ( s, machine_op::MOV, 8, machine_slot_memory ( s.into->exception_slot, 0, 8 ), machine_register ( MACHINE_RAX, 8 ) );
		select_emit ( s, machine_op::MOV, 4, machine_slot_memory ( s.into->exception_slot, 8, 4 ), machine_register ( MACHINE_RDX, 4 ) );
		select_emit ( s, machine_op::JMP, 8, machine_operand ( ), machine_operand ( ) ).target = target;

	}

}

void code::select_arguments ( select_state& s ) {

	const ir_function& from = *s.from;
	const machine_rules& rules = s.into->rules;
	stock::list < int32_t > registers;
	stock::list < int64_t > offsets;
	machine_places used;
	bool takes_rest = false;

	for ( ir_type type : from.parameters ) {

		offsets.push ( rules.by_position ? 8 * used.given : 8 * used.stacked );
		registers.push ( machine_next_place ( rules, used, select_float ( type ) ) );

	}

	for ( const ir_instruction& one : from.values )
		takes_rest = takes_rest || one.op == ir_op::REST_ADDRESS;

	if ( takes_rest )
		select_rest ( s, used );

	for ( int32_t v = 0; v < from.values.count ( ); v++ ) {

		const ir_instruction& one = from.values [ v ];

		if ( one.op != ir_op::PARAMETER )
			continue;

		int32_t index = static_cast < int32_t > ( one.number );
		bool is_float = select_float ( one.type );
		int32_t made = select_vreg ( s, v );
		uint8_t size = select_size ( one.type );
		uint8_t whole = is_float ? 16 : 8;

		if ( registers [ index ] >= 0 ) {

			select_emit ( s, machine_op::COPY, whole, machine_register ( made, whole ), machine_register ( registers [ index ], whole ) );

			continue;

		}

		machine_operand place = select_incoming ( offsets [ index ], size );

		if ( is_float )
			select_emit ( s, one.type == ir_type::F32 ? machine_op::MOVSS : machine_op::MOVSD, size, machine_register ( made, size ), place );
		else if ( size < 4 )
			select_emit ( s, machine_op::MOVZX, 4, machine_register ( made, 4 ), place );
		else
			select_emit ( s, machine_op::MOV, size, machine_register ( made, size ), place );

	}

}

void code::select_rest ( select_state& s, const machine_places& named ) {

	const machine_rules& rules = s.into->rules;

	if ( rules.by_position ) {

		for ( int32_t i = named.given; i < rules.integer_count; i++ )
			select_emit ( s, machine_op::MOV, 8, select_incoming ( 8 * i, 8 ), machine_register ( rules.integers [ i ], 8 ) );

		return;

	}

	machine_slot& area = s.into->slots.emplace ( );

	area.size = 8 * rules.integer_count + 16 * rules.float_count;
	area.align = 16;
	s.rest_slot = s.into->slots.count ( ) - 1;

	for ( int32_t i = named.integers; i < rules.integer_count; i++ )
		select_emit ( s, machine_op::MOV, 8, machine_slot_memory ( s.rest_slot, 8 * i, 8 ), machine_register ( rules.integers [ i ], 8 ) );

	for ( int32_t i = named.floats; i < rules.float_count; i++ )
		select_emit ( s, machine_op::MOVAPS, 16, machine_slot_memory ( s.rest_slot, 8 * rules.integer_count + 16 * i, 16 ), machine_register ( MACHINE_XMM0 + i, 16 ) );

}

void code::select_wide ( select_state& s, uint16_t flags, int32_t address, bool returning, uint32_t& reads ) {

	machine_operand place = select_memory ( s, address, 16 );

	auto move = [ & ] ( machine_op op, uint8_t size, int32_t reg ) {

		place.size = size;
		select_emit ( s, op, size, returning ? machine_register ( reg, size ) : place, returning ? place : machine_register ( reg, size ) );
		reads |= 1u << reg;

	};

	if ( s.into->rules.by_position )
		return move ( machine_op::MOVAPS, 16, MACHINE_XMM0 );

	bool low = ( flags & IR_LOW_FLOAT ) != 0;
	bool high = ( flags & IR_HIGH_FLOAT ) != 0;

	move ( low ? machine_op::MOVSD : machine_op::MOV, 8, low ? MACHINE_XMM0 : MACHINE_RAX );
	place.value += 8;
	move ( high ? machine_op::MOVSD : machine_op::MOV, 8, high ? ( low ? MACHINE_XMM0 + 1 : MACHINE_XMM0 ) : ( low ? MACHINE_RAX : MACHINE_RDX ) );

}

bool code::select_function ( ir_module& module, int32_t function_index, machine_function& out, stock::writer& why ) {

	select_state s;
	const ir_function& from = module.functions [ function_index ];

	s.module = &module;
	s.from = &from;
	s.into = &out;
	s.vreg.fill ( from.values.count ( ), -1 );
	s.folded.fill ( from.values.count ( ), 0 );
	s.slot_of.fill ( from.values.count ( ), -1 );
	s.phi_temp.fill ( from.values.count ( ), -1 );
	s.first_block.fill ( from.blocks.count ( ), -1 );
	s.last_block.fill ( from.blocks.count ( ), -1 );
	s.terminator.fill ( from.blocks.count ( ), -1 );
	ssa_uses ( from, s.uses );
	out.rules = machine_rules_of ( module.system );
	out.parameters = from.parameters.count ( );
	out.place = from.start;

	for ( int32_t v = 0; v < from.values.count ( ); v++ ) {

		const ir_instruction& one = from.values [ v ];

		if ( one.op == ir_op::OUTGOING && one.extra > out.outgoing )
			out.outgoing = one.extra;

		out.takes_stack = out.takes_stack || one.op == ir_op::TAKE_STACK;

		if ( one.op != ir_op::SLOT || ( s.uses [ v ] == 0 && v != from.exception_slot ) )
			continue;

		machine_slot& slot = out.slots.emplace ( );

		slot.size = one.number;
		slot.align = static_cast < int32_t > ( one.extra );
		s.slot_of [ v ] = out.slots.count ( ) - 1;

	}

	for ( const ir_home& one : from.homes )
		out.homes.push ( s.uses [ one.value ] > 0 ? s.slot_of [ one.value ] : -1 );

	out.exception_slot = from.exception_slot >= 0 ? s.slot_of [ from.exception_slot ] : -1;
	out.based = out.exception_slot >= 0 || out.takes_stack;

	stock::list < int32_t > order;

	order.push ( from.entry );

	for ( int32_t i = 0; i < from.blocks.count ( ); i++ ) {

		int32_t b = from.layout.empty ( ) ? i : from.layout [ i ];

		if ( b != from.entry && from.blocks [ b ].alive )
			order.push ( b );

	}

	for ( int32_t b : order ) {

		s.first_block [ b ] = out.blocks.count ( );
		out.blocks.emplace ( ).source = b;
		out.blocks.back ( ).guard = from.blocks [ b ].guard;

	}

	for ( int32_t b : order ) {

		for ( int32_t at : from.blocks [ b ].code ) {

			const ir_instruction& one = from.values [ at ];

			bool chooses = one.op == ir_op::SELECT && module.optimize && !select_float ( one.type ) && from.values [ one.a ].op != ir_op::FEQ && from.values [ one.a ].op != ir_op::FNE;

			if ( ( chooses || one.op == ir_op::BRANCH ) && select_is_compare_folded ( s, at ) )
				s.folded [ one.a ] = 1;

		}

	}

	if ( module.optimize ) {

		select_addresses ( s );
		select_loads ( s );

	}

	s.current = s.first_block [ from.entry ];

	select_arguments ( s );

	for ( int32_t b : order ) {

		s.current = s.first_block [ b ];

		for ( int32_t at : from.blocks [ b ].code ) {

			out.place = from.values [ at ].place;
			select_instruction ( s, at );

		}

		s.last_block [ b ] = s.current;

	}

	select_phis ( s );

	if ( module.system == os::system_kind::LINUX )
		select_landings ( s );

	for ( const machine_block& block : out.blocks ) {

		for ( const machine_instruction& one : block.code ) {

			if ( ( one.op == machine_op::JCC || one.op == machine_op::JMP ) && ( one.target < 0 || one.target >= out.blocks.count ( ) ) ) {

				why.add ( "a jump in the machine code has no target" );

				return false;

			}

		}

	}

	return true;

}