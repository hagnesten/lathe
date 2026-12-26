#include "code/compile/middle/ir/ir.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/memory/bytes/bytes.h"

int32_t code::ir_returned_count ( uint16_t flags ) {

	return ( flags & IR_PIECES ) == 0 ? 2 : ( ( flags & IR_PIECES ) >> IR_PIECES_AT ) + 1;

}

int32_t code::ir_returned_size ( uint16_t flags ) {

	return ( flags & IR_PIECES ) == 0 ? 8 : 4 << ( flags >> IR_PIECE_AT & 3 );

}

bool code::ir_is_float ( ir_type type ) {

	return type == ir_type::F32 || type == ir_type::F64 || ir_is_long_real ( type );

}

bool code::ir_is_long_real ( ir_type type ) {

	return type == ir_type::F80 || type == ir_type::F128;

}

int32_t code::ir_size ( ir_type type ) {

	switch ( type ) {

		case ir_type::B: return 1;
		case ir_type::I8: return 1;
		case ir_type::I16: return 2;
		case ir_type::I32: return 4;
		case ir_type::I64: return 8;
		case ir_type::I128: return 16;
		case ir_type::V128: return 16;
		case ir_type::F80: return 16;
		case ir_type::F128: return 16;
		case ir_type::F32: return 4;
		case ir_type::F64: return 8;
		default: return 0;

	}

}

const char* code::ir_type_name ( ir_type type ) {

	const char* names [ 12 ] = { "none", "b", "i8", "i16", "i32", "i64", "f32", "f64", "i128", "v128", "f80", "f128" };

	return names [ static_cast < int32_t > ( type ) ];

}

const char* code::ir_op_name ( ir_op op ) {

	const char* names [ static_cast < int32_t > ( ir_op::COUNT ) ] = { "nop", "constant", "symbol", "parameter", "slot", "load", "store", "copy_memory", "zero_memory", "add", "sub", "mul", "div_s", "div_u", "rem_s", "rem_u", "and", "or", "xor", "shl", "shr_u", "shr_s", "neg", "not", "fadd", "fsub", "fmul", "fdiv", "fleast", "fmost", "fneg", "fsqrt", "eq", "ne", "lt_s", "le_s", "gt_s", "ge_s", "lt_u", "le_u", "gt_u", "ge_u", "feq", "fne", "flt", "fle", "fgt", "fge", "extend_s", "extend_u", "truncate", "int_to_float_s", "int_to_float_u", "float_to_int_s", "float_to_int_u", "float_widen", "float_narrow", "bits", "select", "call", "phi", "copy", "jump", "branch", "return", "trap", "atomic_cas", "atomic_swap", "atomic_add", "pause", "fence", "segment_load", "thread_address", "mul_high_s", "mul_high_u", "count_leading", "count_trailing", "count_ones", "reverse_bytes", "reverse_bits", "rest_address", "incoming", "outgoing", "listing", "evaluating", "set_stack", "take_stack", "lanes", "guard" };
	int32_t index = static_cast < int32_t > ( op );

	return index >= 0 && index < static_cast < int32_t > ( ir_op::COUNT ) ? names [ index ] : "?";

}

bool code::ir_is_terminator ( ir_op op ) {

	return op == ir_op::JUMP || op == ir_op::BRANCH || op == ir_op::RETURN || op == ir_op::TRAP;

}

code::ir_op code::ir_opposite ( ir_op compare ) {

	switch ( compare ) {

		case ir_op::EQ: return ir_op::NE;
		case ir_op::NE: return ir_op::EQ;
		case ir_op::LT_S: return ir_op::GE_S;
		case ir_op::GE_S: return ir_op::LT_S;
		case ir_op::GT_S: return ir_op::LE_S;
		case ir_op::LE_S: return ir_op::GT_S;
		case ir_op::LT_U: return ir_op::GE_U;
		case ir_op::GE_U: return ir_op::LT_U;
		case ir_op::GT_U: return ir_op::LE_U;
		case ir_op::LE_U: return ir_op::GT_U;
		case ir_op::FEQ: return ir_op::FNE;
		case ir_op::FNE: return ir_op::FEQ;
		default: return ir_op::NOP;

	}

}

bool code::ir_is_compare ( ir_op op ) {

	return op >= ir_op::EQ && op <= ir_op::FGE;

}

bool code::ir_has_effect ( ir_op op ) {

	return op == ir_op::STORE || op == ir_op::COPY_MEMORY || op == ir_op::ZERO_MEMORY || op == ir_op::CALL || op == ir_op::LISTING || op == ir_op::SET_STACK || op == ir_op::TAKE_STACK || op == ir_op::GUARD || ( op >= ir_op::ATOMIC_CAS && op <= ir_op::SEGMENT_LOAD ) || ir_is_terminator ( op );

}

bool code::ir_takes_list ( ir_op op ) {

	return op == ir_op::CALL || op == ir_op::LISTING;

}

uint64_t code::ir_name_key ( const char* name, int32_t size ) {

	return stock::hash_bytes ( name, size, HASH_SECOND ) | 1ull;

}

int32_t code::ir_symbol_find ( const ir_module& module, const char* name, int32_t size ) {

	int32_t found = stock::lookup_find ( module.named, ir_name_key ( name, size ) );

	if ( found >= 0 && module.symbols [ found ].name.size ( ) == size && stock::bytes_equal ( module.symbols [ found ].name.get ( ), name, size ) )
		return found;

	if ( found < 0 )
		return -1;

	for ( int32_t i = 0; i < module.symbols.count ( ); i++ )
		if ( module.symbols [ i ].name.size ( ) == size && stock::bytes_equal ( module.symbols [ i ].name.get ( ), name, size ) )
			return i;

	return -1;

}

int32_t code::ir_symbol_find_shown ( const ir_module& module, const char* name, int32_t size ) {

	int32_t found = ir_symbol_find ( module, name, size );

	if ( found >= 0 )
		return found;

	for ( int32_t i = 0; i < module.symbols.count ( ); i++ )
		if ( module.symbols [ i ].shown.size ( ) == size && stock::bytes_equal ( module.symbols [ i ].shown.get ( ), name, size ) )
			return i;

	return -1;

}

int32_t code::ir_symbol_add ( ir_module& module, const char* name, int32_t size, ir_symbol_kind kind ) {

	uint64_t key = ir_name_key ( name, size );
	ir_symbol& made = module.symbols.emplace ( );

	made.name = stock::text ( name, size );
	made.shown = made.name;
	made.kind = kind;

	if ( stock::lookup_find ( module.named, key ) < 0 )
		stock::lookup_set ( module.named, key, module.symbols.count ( ) - 1 );

	return module.symbols.count ( ) - 1;

}

int32_t code::ir_block_add ( ir_function& into ) {

	into.blocks.emplace ( );

	return into.blocks.count ( ) - 1;

}

void code::ir_block_enter ( ir_function& into, int32_t block ) {

	into.current = block;

}

bool code::ir_block_open ( const ir_function& into ) {

	if ( into.current < 0 )
		return false;

	const ir_block& here = into.blocks [ into.current ];

	return here.code.empty ( ) || !ir_is_terminator ( into.values [ here.code.back ( ) ].op );

}

int32_t code::ir_add ( ir_function& into, ir_op op, ir_type type, int32_t a, int32_t b, int32_t c ) {

	ir_instruction made;

	made.op = op;
	made.type = type;
	made.a = a;
	made.b = b;
	made.c = c;
	made.place = into.place;
	into.wide = into.wide || type == ir_type::I128;
	into.longs = into.longs || ir_is_long_real ( type );

	if ( op == ir_op::CONSTANT || op == ir_op::SYMBOL || op == ir_op::PARAMETER || op == ir_op::SLOT || op == ir_op::INCOMING || op == ir_op::OUTGOING ) {

		into.values.push ( made );

		return into.values.count ( ) - 1;

	}

	if ( !ir_block_open ( into ) )
		ir_block_enter ( into, ir_block_add ( into ) );

	made.block = into.current;
	into.values.push ( made );
	into.blocks [ into.current ].code.push ( into.values.count ( ) - 1 );

	return into.values.count ( ) - 1;

}

int32_t code::ir_constant ( ir_function& into, ir_type type, int64_t number ) {

	int32_t made = ir_add ( into, ir_op::CONSTANT, type );

	into.values [ made ].number = number;

	return made;

}

int32_t code::ir_float ( ir_function& into, float value ) {

	uint32_t bits = 0;

	stock::bytes_copy ( &bits, &value, 4 );

	return ir_constant ( into, ir_type::F32, static_cast < int64_t > ( bits ) );

}

int32_t code::ir_double ( ir_function& into, double value ) {

	int64_t bits = 0;

	stock::bytes_copy ( &bits, &value, 8 );

	return ir_constant ( into, ir_type::F64, bits );

}

int32_t code::ir_long_real ( ir_function& into, ir_type type, int64_t low, int64_t high ) {

	int32_t made = ir_constant ( into, type, low );

	into.values [ made ].extra = high;

	return made;

}

int32_t code::ir_symbol_address ( ir_function& into, int32_t symbol ) {

	int32_t made = ir_add ( into, ir_op::SYMBOL, ir_type::I64 );

	into.values [ made ].number = symbol;

	return made;

}

int32_t code::ir_parameter ( ir_function& into, int32_t index ) {

	int32_t made = ir_add ( into, ir_op::PARAMETER, index < into.parameters.count ( ) ? into.parameters [ index ] : ir_type::I64 );

	into.values [ made ].number = index;

	return made;

}

int32_t code::ir_slot ( ir_function& into, int64_t size, int32_t align ) {

	int32_t made = ir_add ( into, ir_op::SLOT, ir_type::I64 );

	into.values [ made ].number = size > 0 ? size : 1;
	into.values [ made ].extra = align > 0 ? align : 1;

	return made;

}

int32_t code::ir_incoming ( ir_function& into, int64_t offset ) {

	int32_t made = ir_add ( into, ir_op::INCOMING, ir_type::I64 );

	into.values [ made ].number = offset;

	return made;

}

int32_t code::ir_outgoing ( ir_function& into, int64_t offset, int64_t size ) {

	int32_t made = ir_add ( into, ir_op::OUTGOING, ir_type::I64 );

	into.values [ made ].number = offset;
	into.values [ made ].extra = size;

	return made;

}

int32_t code::ir_flag ( ir_function& into, ir_type type ) {

	int32_t slot = ir_slot ( into, ir_size ( type ), ir_size ( type ) );
	ir_instruction clear;

	clear.op = ir_op::STORE;
	clear.a = slot;
	clear.b = ir_constant ( into, type, 0 );
	clear.block = into.entry;
	into.values.push ( clear );
	into.blocks [ into.entry ].code.insert ( 0, into.values.count ( ) - 1 );

	return slot;

}

bool code::ir_can_place ( const ir_function& from, int32_t slot, int32_t address, int64_t room ) {

	const ir_instruction& one = from.values [ slot ];

	if ( one.op == ir_op::PHI ) {

		for ( int32_t i = 0; i < one.count; i++ )
			if ( !ir_can_place ( from, from.operands [ one.first + i * 2 + 1 ], address, room ) )
				return false;

		return true;

	}

	int32_t base = address;

	while ( from.values [ base ].block >= 0 && base > slot ) {

		const ir_instruction& step = from.values [ base ];

		if ( step.op != ir_op::ADD || from.values [ step.b ].op != ir_op::CONSTANT )
			return false;

		base = step.a;

	}

	return one.op == ir_op::SLOT && one.number <= room;

}

void code::ir_place_slot ( ir_function& into, int32_t slot, int32_t address ) {

	const ir_instruction one = into.values [ slot ];

	if ( one.op == ir_op::PHI ) {

		for ( int32_t i = 0; i < one.count; i++ )
			ir_place_slot ( into, into.operands [ one.first + i * 2 + 1 ], address );

		return;

	}

	int32_t base = address;
	int64_t offset = 0;

	while ( into.values [ base ].block >= 0 && base > slot ) {

		offset += into.values [ into.values [ base ].b ].number;
		base = into.values [ base ].a;

	}

	ir_instruction made;
	int32_t home = into.values [ base ].block;

	made.op = offset != 0 ? ir_op::ADD : ir_op::COPY;
	made.type = ir_type::I64;
	made.a = base;
	made.b = offset != 0 ? ir_constant ( into, ir_type::I64, offset ) : -1;
	made.block = home >= 0 ? home : into.entry;
	into.values [ slot ] = made;

	stock::list < int32_t >& code = into.blocks [ made.block ].code;
	int32_t at = home >= 0 ? code.find ( base ) + 1 : 0;

	while ( at < code.count ( ) && into.values [ code [ at ] ].op == ir_op::PHI )
		at++;

	code.insert ( at, slot );

}

int32_t code::ir_load ( ir_function& into, ir_type type, int32_t address ) {

	return ir_add ( into, ir_op::LOAD, type, address );

}

void code::ir_store ( ir_function& into, int32_t address, int32_t value ) {

	ir_add ( into, ir_op::STORE, ir_type::NONE, address, value );

}

void code::ir_copy_memory ( ir_function& into, int32_t to, int32_t from, int64_t size ) {

	if ( size <= 0 )
		return;

	int32_t made = ir_add ( into, ir_op::COPY_MEMORY, ir_type::NONE, to, from );

	into.values [ made ].number = size;

}

void code::ir_zero_memory ( ir_function& into, int32_t to, int64_t size ) {

	if ( size <= 0 )
		return;

	int32_t made = ir_add ( into, ir_op::ZERO_MEMORY, ir_type::NONE, to );

	into.values [ made ].number = size;

}

int32_t code::ir_offset ( ir_function& into, int32_t address, int64_t offset ) {

	if ( offset == 0 )
		return address;

	return ir_add ( into, ir_op::ADD, ir_type::I64, address, ir_constant ( into, ir_type::I64, offset ) );

}

int32_t code::ir_call ( ir_function& into, ir_type result, int32_t callee, int32_t symbol, const int32_t* arguments, int32_t count ) {

	int32_t first = into.operands.count ( );

	into.operands.add ( arguments, count );

	int32_t made = ir_add ( into, ir_op::CALL, result, callee );

	into.values [ made ].first = first;
	into.values [ made ].count = count;
	into.values [ made ].number = symbol;

	if ( callee < 0 )
		into.values [ made ].flags |= IR_DIRECT;

	return made;

}

void code::ir_list ( ir_function& into, ir_listing&& listing, const stock::list < int32_t >& values ) {

	int32_t first = into.operands.count ( );

	into.operands.add ( values.data ( ), values.count ( ) );

	int32_t made = ir_add ( into, ir_op::LISTING, ir_type::NONE );

	into.values [ made ].first = first;
	into.values [ made ].count = values.count ( );
	into.values [ made ].number = into.listings.count ( );
	into.listings.push ( stock::move ( listing ) );

}

int32_t code::ir_phi ( ir_function& into, ir_type type ) {

	return ir_add ( into, ir_op::PHI, type );

}

void code::ir_phi_add ( ir_function& into, int32_t phi, int32_t block, int32_t value ) {

	const ir_instruction& one = into.values [ phi ];
	int32_t first = into.operands.count ( );
	int32_t old_first = one.first;
	int32_t old_count = one.count * 2;

	if ( old_first + old_count == first ) {

		into.operands.push ( block );
		into.operands.push ( value );
		into.values [ phi ].count++;

		return;

	}

	for ( int32_t i = 0; i < old_count; i++ ) {

		int32_t kept = into.operands [ old_first + i ];

		into.operands.push ( kept );

	}

	into.operands.push ( block );
	into.operands.push ( value );
	into.values [ phi ].first = first;
	into.values [ phi ].count++;

}

void code::ir_jump ( ir_function& into, int32_t block ) {

	if ( !ir_block_open ( into ) )
		return;

	int32_t made = ir_add ( into, ir_op::JUMP, ir_type::NONE );

	into.values [ made ].number = block;

}

void code::ir_branch ( ir_function& into, int32_t condition, int32_t yes, int32_t no ) {

	if ( !ir_block_open ( into ) )
		return;

	int32_t made = ir_add ( into, ir_op::BRANCH, ir_type::NONE, condition );

	into.values [ made ].number = yes;
	into.values [ made ].extra = no;

}

void code::ir_return ( ir_function& into, int32_t value ) {

	if ( !ir_block_open ( into ) )
		return;

	int32_t made = ir_add ( into, ir_op::RETURN, ir_type::NONE, value );

	into.values [ made ].flags = value >= 0 ? into.returning : static_cast < uint16_t > ( into.returning & ~IR_WIDE );
	into.longs = into.longs || ( into.values [ made ].flags & IR_LONG_PAIR ) != 0;

}

int32_t code::ir_phi_value ( const ir_function& from, const ir_instruction& phi, int32_t block ) {

	int32_t at = 0;

	while ( from.operands [ phi.first + at * 2 ] != block )
		at++;

	return from.operands [ phi.first + at * 2 + 1 ];

}

int32_t code::ir_invoke_pad ( const ir_function& from, int32_t block ) {

	const ir_block& one = from.blocks [ block ];
	int32_t count = one.code.count ( );

	if ( count < 2 || from.values [ one.code [ count - 1 ] ].op != ir_op::JUMP )
		return -1;

	const ir_instruction& call = from.values [ one.code [ count - 2 ] ];

	return call.flags & IR_INVOKE ? static_cast < int32_t > ( call.extra ) : -1;

}

void code::ir_successors ( const ir_function& from, int32_t block, int32_t* out, int32_t& count ) {

	count = 0;

	const ir_block& one = from.blocks [ block ];

	if ( one.code.empty ( ) )
		return;

	const ir_instruction& last = from.values [ one.code.back ( ) ];

	if ( last.op == ir_op::JUMP ) {

		out [ count++ ] = static_cast < int32_t > ( last.number );

		int32_t pad = ir_invoke_pad ( from, block );

		if ( pad >= 0 && pad != last.number )
			out [ count++ ] = pad;

	} else if ( last.op == ir_op::BRANCH ) {

		out [ count++ ] = static_cast < int32_t > ( last.number );

		if ( last.extra != last.number )
			out [ count++ ] = static_cast < int32_t > ( last.extra );

	}

}

void code::ir_predecessors ( const ir_function& from, stock::list < stock::list < int32_t > >& out ) {

	out.clear ( );
	out.resize ( from.blocks.count ( ) );

	for ( int32_t b = 0; b < from.blocks.count ( ); b++ ) {

		if ( !from.blocks [ b ].alive )
			continue;

		int32_t next [ 2 ];
		int32_t count = 0;

		ir_successors ( from, b, next, count );

		for ( int32_t i = 0; i < count; i++ )
			out [ next [ i ] ].push ( b );

	}

}

void code::ir_write_value ( const ir_function& from, int32_t value, stock::writer& out ) {

	if ( value < 0 ) {

		out.add ( "-" );

		return;

	}

	const ir_instruction& one = from.values [ value ];

	if ( one.op == ir_op::CONSTANT ) {

		if ( one.type == ir_type::F32 ) {

			float real = 0.0f;
			uint32_t bits = static_cast < uint32_t > ( one.number );

			stock::bytes_copy ( &real, &bits, 4 );
			out.real ( real ).add ( "f" );

		} else if ( one.type == ir_type::F64 ) {

			double real = 0.0;

			stock::bytes_copy ( &real, &one.number, 8 );
			out.real ( real );

		} else {

			out.number ( one.number );

		}

		return;

	}

	out.letter ( 'v' ).number ( value );

}

void code::ir_write_function ( const ir_module& module, const ir_function& from, stock::writer& out ) {

	out.add ( "function " ).add ( from.symbol >= 0 ? module.symbols [ from.symbol ].name.get ( ) : "?" ).add ( " (" );

	for ( int32_t i = 0; i < from.parameters.count ( ); i++ )
		out.add ( i > 0 ? ", " : " " ).add ( ir_type_name ( from.parameters [ i ] ) );

	out.add ( " ) " ).add ( ir_type_name ( from.result ) ).letter ( '\n' );

	for ( int32_t v = 0; v < from.values.count ( ); v++ ) {

		const ir_instruction& one = from.values [ v ];

		if ( one.op == ir_op::SLOT )
			out.add ( "  v" ).number ( v ).add ( " = slot " ).number ( one.number ).add ( " align " ).number ( one.extra ).letter ( '\n' );
		else if ( one.op == ir_op::INCOMING || one.op == ir_op::OUTGOING )
			out.add ( "  v" ).number ( v ).add ( " = " ).add ( ir_op_name ( one.op ) ).letter ( ' ' ).number ( one.number ).letter ( '\n' );
		else if ( one.op == ir_op::PARAMETER )
			out.add ( "  v" ).number ( v ).add ( " = parameter." ).add ( ir_type_name ( one.type ) ).letter ( ' ' ).number ( one.number ).letter ( '\n' );
		else if ( one.op == ir_op::SYMBOL )
			out.add ( "  v" ).number ( v ).add ( " = symbol " ).add ( module.symbols [ static_cast < int32_t > ( one.number ) ].name ).letter ( '\n' );

	}

	for ( int32_t b = 0; b < from.blocks.count ( ); b++ ) {

		const ir_block& block = from.blocks [ b ];

		if ( !block.alive )
			continue;

		out.letter ( 'b' ).number ( b ).add ( ":\n" );

		for ( int32_t at : block.code ) {

			const ir_instruction& one = from.values [ at ];

			out.add ( "  " );

			if ( one.type != ir_type::NONE )
				out.letter ( 'v' ).number ( at ).add ( " = " );

			out.add ( ir_op_name ( one.op ) );

			if ( one.type != ir_type::NONE )
				out.letter ( '.' ).add ( ir_type_name ( one.type ) );

			if ( one.op == ir_op::JUMP ) {

				out.add ( " b" ).number ( one.number );

			} else if ( one.op == ir_op::BRANCH ) {

				out.letter ( ' ' );
				ir_write_value ( from, one.a, out );
				out.add ( " b" ).number ( one.number ).add ( " b" ).number ( one.extra );

			} else if ( one.op == ir_op::PHI ) {

				for ( int32_t i = 0; i < one.count; i++ ) {

					out.add ( i > 0 ? ", [b" : " [b" ).number ( from.operands [ one.first + i * 2 ] ).letter ( ' ' );
					ir_write_value ( from, from.operands [ one.first + i * 2 + 1 ], out );
					out.letter ( ']' );

				}

			} else if ( ir_takes_list ( one.op ) ) {

				out.letter ( ' ' );

				if ( one.flags & IR_DIRECT )
					out.add ( module.symbols [ static_cast < int32_t > ( one.number ) ].name );
				else if ( one.op == ir_op::CALL )
					ir_write_value ( from, one.a, out );

				out.add ( " (" );

				for ( int32_t i = 0; i < one.count; i++ ) {

					out.add ( i > 0 ? ", " : " " );
					ir_write_value ( from, from.operands [ one.first + i ], out );

				}

				out.add ( " )" );

				if ( one.flags & IR_INVOKE )
					out.add ( " unwind b" ).number ( one.extra );

			} else {

				if ( one.a >= 0 ) {

					out.letter ( ' ' );
					ir_write_value ( from, one.a, out );

				}

				if ( one.b >= 0 ) {

					out.add ( ", " );
					ir_write_value ( from, one.b, out );

				}

				if ( one.c >= 0 ) {

					out.add ( ", " );
					ir_write_value ( from, one.c, out );

				}

				if ( one.op == ir_op::COPY_MEMORY || one.op == ir_op::ZERO_MEMORY )
					out.add ( " size " ).number ( one.number );

			}

			out.letter ( '\n' );

		}

	}

}