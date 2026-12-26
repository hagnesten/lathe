#include "code/compile/front/wide/wide_calls/wide_calls.h"
#include "code/compile/back/machine/machine.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/lanes/lanes.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

const code::wide_function* code::wide_of ( const translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	return one.record >= 0 || one.body_first >= 0 ? nullptr : wide_named ( names_letters ( t.names, one.name ) );

}

void code::wide_bytes ( stock::list < uint8_t >& out, const int32_t* bytes, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ )
		out.push ( static_cast < uint8_t > ( bytes [ i ] ) );

}

void code::wide_prefix ( stock::list < uint8_t >& out, const wide_form& form, int32_t reg, int32_t other, int32_t rm ) {

	int32_t prefix = form.form & WIDE_PREFIX;
	int32_t map = ( form.form & WIDE_3A ) >> WIDE_MAP_AT;

	if ( form.form & WIDE_VEX ) {

		const int32_t bytes [ 4 ] = { 0xC4, ( reg < 8 ? 0x80 : 0 ) | 0x40 | ( rm < 8 ? 0x20 : 0 ) | ( map == 0 ? 1 : map ), ( form.form & WIDE_W ) | ( ~other & 15 ) << 3 | ( form.wide ? 4 : 0 ) | prefix, form.opcode };

		wide_bytes ( out, bytes, 4 );

		return;

	}

	int32_t rex = ( form.form & WIDE_W ? 0x48 : 0 ) | ( rm < 8 ? 0 : 0x41 );

	if ( prefix == WIDE_66 || ( form.form & WIDE_SHORT ) )
		out.push ( 0x66 );

	if ( prefix == WIDE_F3 || prefix == WIDE_F2 )
		out.push ( prefix == WIDE_F3 ? 0xF3 : 0xF2 );

	if ( rex != 0 )
		out.push ( static_cast < uint8_t > ( rex ) );

	out.push ( 0x0F );

	if ( map != 0 )
		out.push ( ( form.form & WIDE_3A ) == WIDE_3A ? 0x3A : 0x38 );

	out.push ( form.opcode );

}

void code::wide_register ( stock::list < uint8_t >& out, const wide_form& form, int32_t reg, int32_t other, int32_t rm ) {

	wide_prefix ( out, form, reg, other, rm );
	out.push ( static_cast < uint8_t > ( 0xC0 | ( reg & 7 ) << 3 | ( rm & 7 ) ) );

}

void code::wide_memory ( stock::list < uint8_t >& out, const wide_form& form, int32_t reg, int32_t other, int32_t address ) {

	wide_prefix ( out, form, reg, other, address );
	out.push ( static_cast < uint8_t > ( ( reg & 7 ) << 3 | ( address & 7 ) ) );

}

void code::wide_give ( wide_call_state& state, int32_t where, int32_t value ) {

	state.listing.inputs.push ( where );
	state.values.push ( value );

}

void code::wide_take ( translation& t, wide_call_state& state, int32_t where, int32_t value, bool wide ) {

	const int32_t rooms [ 3 ] = { MACHINE_R8, MACHINE_R9, MACHINE_R11 };
	int32_t used = 0;

	if ( !wide )
		return wide_give ( state, MACHINE_XMM0 + where, lower_load ( t, ir_type::V128, value ) );

	while ( state.listing.inputs.has ( rooms [ used ] ) )
		used++;

	wide_give ( state, rooms [ used ], value );
	wide_memory ( state.listing.bytes, { WIDE_VEX, 0x10, true }, where, 0, rooms [ used ] );

}

bool code::wide_arguments ( translation& t, const wide_function& called, wide_call_state& state, const type_entry& type, const stock::list < int32_t >& given, int32_t place ) {

	for ( int32_t i = 0; i < given.count ( ); i++ ) {

		int32_t value = given [ i ];
		bool wide = scopes_size ( t, t.types.lists [ type.first + i ] ) == WIDE_SIZE;

		switch ( called.roles [ i ] ) {

			case 'x': wide_take ( t, state, WIDE_MASK, value, wide ); state.masked = true; break;
			case 'v': wide_take ( t, state, WIDE_FIRST, value, wide ); break;
			case 'm': wide_take ( t, state, WIDE_SECOND, value, wide ); break;
			case 'd': wide_take ( t, state, WIDE_INTO, value, wide ); state.into = WIDE_INTO; break;
			case 'p': wide_give ( state, MACHINE_RCX, value ); state.second = MACHINE_RCX; state.memory = true; break;
			case 'g': wide_give ( state, MACHINE_RDX, value ); state.second = MACHINE_RDX; break;
			case 'G': wide_give ( state, MACHINE_RCX, value ); break;
			case 'A': wide_give ( state, MACHINE_RAX, value ); break;
			case 'D': wide_give ( state, MACHINE_RDX, value ); break;

			case 'c':

				wide_give ( state, MACHINE_RCX, value );
				wide_register ( state.listing.bytes, { WIDE_66 | WIDE_VEX, 0x6E, false }, WIDE_SECOND, 0, MACHINE_RCX );

				break;

			case 'i':

				if ( !lanes_constant ( t, called.name, value, place, state.byte ) )
					return false;

				break;

		}

	}

	return true;

}

void code::wide_gather ( wide_call_state& state, int32_t scale, bool everything ) {

	stock::list < uint8_t >& out = state.listing.bytes;
	int32_t shift = 0;

	while ( 1 << shift < scale )
		shift++;

	if ( everything ) {

		wide_register ( out, { WIDE_66 | WIDE_VEX, 0x76, state.form.wide }, WIDE_FIRST, WIDE_FIRST, WIDE_FIRST );
		wide_register ( out, { WIDE_VEX, 0x57, state.form.wide }, WIDE_INTO, WIDE_INTO, WIDE_INTO );

	}

	wide_prefix ( out, state.form, WIDE_INTO, WIDE_FIRST, MACHINE_RCX );
	out.push ( WIDE_INTO << 3 | 4 );
	out.push ( static_cast < uint8_t > ( shift << 6 | WIDE_SECOND << 3 | MACHINE_RCX ) );
	state.into = WIDE_INTO;

}

void code::wide_instruction ( const wide_function& called, wide_call_state& state ) {

	stock::list < uint8_t >& out = state.listing.bytes;
	int32_t other = 0;

	for ( const char* role = called.roles; *role; role++ )
		if ( *role == 'v' )
			other = WIDE_FIRST;

	if ( called.result == '3' || called.result == '7' )
		wide_register ( out, state.form, called.result - '0', WIDE_FIRST, WIDE_SECOND );
	else if ( state.memory )
		wide_memory ( out, state.form, state.into, other, state.second );
	else
		wide_register ( out, state.form, state.into, other, state.second );

	if ( state.masked && ( state.form.form & WIDE_VEX ) )
		out.push ( WIDE_MASK << 4 );

	if ( state.byte != WIDE_NO_BYTE )
		out.push ( static_cast < uint8_t > ( state.byte ) );

}

void code::wide_keep ( wide_call_state& state, char result, bool wide ) {

	stock::list < uint8_t >& out = state.listing.bytes;
	const char* flags = "zcaos";
	const int32_t sets [ 5 ] = { 0x94, 0x92, 0x97, 0x90, 0x98 };

	for ( int32_t i = 0; i < 5; i++ ) {

		if ( flags [ i ] != result )
			continue;

		const int32_t bytes [ 6 ] = { 0x0F, sets [ i ], 0xC0 | MACHINE_RCX, 0x0F, 0xB6, 0xC0 | MACHINE_RCX << 3 | MACHINE_RCX };

		wide_bytes ( out, bytes, 6 );
		result = 'r';

	}

	if ( result == 'r' || result == 'e' ) {

		const int32_t bytes [ 3 ] = { 0x49, 0x89, MACHINE_RCX << 3 | ( MACHINE_R10 & 7 ) };

		wide_bytes ( out, bytes, 3 );

	} else if ( result != '-' ) {

		int32_t from = result == '0' ? 0 : result == 'm' ? WIDE_SECOND : state.into;

		wide_memory ( out, { static_cast < uint8_t > ( state.form.form & WIDE_VEX ), 0x11, wide }, from, 0, MACHINE_R10 );

	}

	if ( state.form.wide ) {

		const int32_t bytes [ 3 ] = { 0xC5, 0xF8, 0x77 };

		wide_bytes ( out, bytes, 3 );

	}

}

void code::wide_run ( translation& t, const wide_function& called, const type_entry& type, const stock::list < int32_t >& given, int32_t slot, int32_t place ) {

	wide_call_state state;
	bool wide = scopes_size ( t, type.base ) == WIDE_SIZE;

	state.form.form = called.form;
	state.form.opcode = called.opcode;
	state.form.wide = wide;

	for ( int32_t i = 0; i < type.count; i++ )
		state.form.wide = state.form.wide || scopes_size ( t, t.types.lists [ type.first + i ] ) == WIDE_SIZE;

	if ( state.form.wide )
		state.form.form |= WIDE_VEX;

	if ( slot >= 0 )
		wide_give ( state, MACHINE_R10, slot );

	if ( !wide_arguments ( t, called, state, type, given, place ) )
		return;

	if ( called.result == 'r' )
		state.into = MACHINE_RCX;

	if ( called.result == 'e' )
		state.second = MACHINE_RCX;

	if ( called.result == 'g' || called.result == 'h' )
		wide_gather ( state, state.byte, called.result == 'g' );
	else
		wide_instruction ( called, state );

	wide_keep ( state, called.result, wide );
	state.listing.clobbers = 1u << MACHINE_RCX;

	for ( int32_t i = 0; i < 4; i++ )
		state.listing.clobbers |= 1u << ( MACHINE_XMM0 + i );

	ir_list ( *lower_function ( t ), stock::move ( state.listing ), state.values );

}

void code::wide_move ( translation& t, const wide_function& called, const type_entry& type, const stock::list < int32_t >& given, int32_t slot ) {

	int32_t count = given.count ( );
	int64_t size = count == 0 ? 0 : scopes_size ( t, t.types.lists [ type.first ] );

	if ( called.way == wide_way::CLEARED )
		return lower_zero ( t, slot, WIDE_SIZE );

	if ( called.way == wide_way::KEPT ) {

		int64_t whole = scopes_size ( t, type.base );
		int64_t shared = size < whole ? size : whole;

		lower_copy ( t, slot, given [ 0 ], shared );

		if ( shared < whole )
			lower_zero ( t, lower_offset ( t, slot, shared ), whole - shared );

		return;

	}

	for ( int64_t i = 0; i < WIDE_SIZE / size; i++ ) {

		int32_t value = given [ called.way == wide_way::SPREAD ? 0 : called.way == wide_way::LISTED ? static_cast < int32_t > ( i ) : count - 1 - static_cast < int32_t > ( i ) ];
		int32_t to = lower_offset ( t, slot, i * size );

		if ( size == 16 )
			lower_copy ( t, to, value, size );
		else
			lower_store ( t, to, value );

	}

}

int32_t code::wide_element ( translation& t, const wide_function& called, const type_entry& type, const stock::list < int32_t >& given, int32_t slot, int32_t place ) {

	const ir_type parts [ 9 ] = { ir_type::NONE, ir_type::I8, ir_type::I16, ir_type::NONE, ir_type::I32, ir_type::NONE, ir_type::NONE, ir_type::NONE, ir_type::I64 };
	int32_t size = called.opcode;
	int32_t index = 0;

	if ( !lanes_constant ( t, called.name, given.back ( ), place, index ) )
		return -1;

	int32_t from = called.way == wide_way::PUT ? slot : given [ 0 ];

	if ( called.way == wide_way::PUT )
		lower_copy ( t, slot, given [ 0 ], WIDE_SIZE );

	int32_t at = lower_offset ( t, from, ( index & ( WIDE_SIZE / size - 1 ) ) * size );

	if ( called.way == wide_way::PUT ) {

		lower_store ( t, at, size < 4 ? lower_add ( t, ir_op::TRUNCATE, parts [ size ], given [ 1 ] ) : given [ 1 ] );

		return -1;

	}

	int32_t value = lower_load ( t, parts [ size ], at );

	return size < 4 ? lower_add ( t, ir_op::EXTEND_U, lower_type ( t, type.base ), value ) : value;

}

code::operand code::wide_call ( translation& t, const wide_function& called, int32_t function_type, const stock::list < operand >& arguments, int32_t place ) {

	const type_entry type = types_at ( t.types, function_type );
	bool packed = lower_type ( t, type.base ) == ir_type::V128;
	bool record = types_is_record ( t.types, type.base );
	bool nothing = types_kind ( t.types, type.base ) == type_kind::VOID;
	stock::list < int32_t > given;
	operand made;

	for ( int32_t i = 0; i < type.count; i++ ) {

		int32_t taken = t.types.lists [ type.first + i ];
		int32_t value = calls_pass ( t, arguments [ i ], taken, place );

		if ( lower_type ( t, taken ) == ir_type::V128 && lower_live ( t ) ) {

			int32_t held = lower_slot ( t, WIDE_SIZE / 2, WIDE_SIZE / 2 );

			lower_store ( t, held, value );
			value = held;

		}

		given.push ( value );

	}

	made.place = place;
	made.type = types_unqualified ( t.types, type.base );
	made.kind = record ? operand_kind::ADDRESS : operand_kind::VALUE;
	made.fresh = record;

	if ( !lower_live ( t ) || called.way == wide_way::NOTHING )
		return made;

	int32_t slot = nothing || called.way == wide_way::TAKEN ? -1 : lower_slot ( t, record || packed ? scopes_size ( t, type.base ) : 8, record || packed ? WIDE_SIZE : 8 );

	if ( called.way == wide_way::TAKEN || called.way == wide_way::PUT )
		made.value = wide_element ( t, called, type, given, slot, place );
	else if ( called.way == wide_way::DONE )
		wide_run ( t, called, type, given, slot, place );
	else
		wide_move ( t, called, type, given, slot );

	if ( record )
		made.value = slot;
	else if ( slot >= 0 )
		made.value = lower_load ( t, lower_type ( t, type.base ), slot );

	return made;

}