#include "code/compile/front/lower/lower.h"
#include "code/compile/middle/long_reals/long_reals.h"
#include "code/compile/middle/optimize/optimize.h"
#include "code/compile/front/member_pointers/member_pointers.h"

code::ir_function* code::lower_function ( translation& t ) {

	if ( t.emit < 0 || t.discard )
		return nullptr;

	return &t.module.functions [ t.emissions [ t.emit ].ir ];

}

void code::lower_at ( translation& t, int32_t place ) {

	ir_function* into = lower_function ( t );

	if ( into )
		into->place = place;

}

int32_t code::lower_homes ( translation& t ) {

	const ir_function* into = lower_function ( t );

	return into ? into->homes.count ( ) : 0;

}

void code::lower_home ( translation& t, int32_t name, int32_t type, int32_t address, int32_t place, bool parameter ) {

	ir_function* into = lower_function ( t );

	if ( !t.module.debug || !into || name < 0 || address < 0 )
		return;

	ir_home home;

	home.value = address;
	home.name = name;
	home.type = type;
	home.place = place;
	home.parameter = parameter;
	home.indirect = t.module.in_memory && into->values [ address ].op != ir_op::SLOT && t.emissions [ t.emit ].coroutine.promise_type == 0;

	if ( home.indirect ) {

		home.value = lower_slot ( t, 8, 8 );
		lower_store ( t, home.value, address );

	}

	into->homes.push ( home );

}

void code::lower_close_homes ( translation& t, int32_t before, int32_t first, int32_t last ) {

	ir_function* into = lower_function ( t );

	for ( int32_t i = before; into && i < into->homes.count ( ); i++ ) {

		ir_home& home = into->homes [ i ];

		if ( home.last >= 0 )
			continue;

		home.first = first;
		home.last = last;

	}

}

bool code::lower_live ( const translation& t ) {

	return t.emit >= 0 && !t.discard;

}

code::ir_type code::lower_type ( const translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	switch ( one.kind ) {

		case type_kind::BOOL:
		case type_kind::CHAR:
		case type_kind::SCHAR:
		case type_kind::UCHAR:
		case type_kind::CHAR8:

			return ir_type::I8;

		case type_kind::SHORT:
		case type_kind::USHORT:
		case type_kind::CHAR16:

			return ir_type::I16;

		case type_kind::INT:
		case type_kind::UINT:
		case type_kind::CHAR32:

			return ir_type::I32;

		case type_kind::LLONG:
		case type_kind::ULLONG:
		case type_kind::NULLPTR:
		case type_kind::REFERENCE:
		case type_kind::RVALUE:

			return ir_type::I64;

		case type_kind::POINTER:
		case type_kind::WCHAR:
		case type_kind::LONG:
		case type_kind::ULONG: {

			int32_t size = types_builtin_size ( t.types, type );

			return size == 2 ? ir_type::I16 : size == 4 ? ir_type::I32 : ir_type::I64;

		}

		case type_kind::MEMBER:

			return member_pointers_ir ( t, type );

		case type_kind::INT128:
		case type_kind::UINT128:

			return ir_type::I128;

		case type_kind::SIZED: {

			int32_t size = types_builtin_size ( t.types, type );

			return size == 1 ? ir_type::I8 : size == 2 ? ir_type::I16 : size == 4 ? ir_type::I32 : size == 8 ? ir_type::I64 : ir_type::I128;

		}

		case type_kind::VECTOR:

			return types_builtin_size ( t.types, type ) == 8 ? ir_type::F64 : ir_type::V128;

		case type_kind::FLOAT:

			return ir_type::F32;

		case type_kind::DOUBLE:

			return ir_type::F64;

		case type_kind::LDOUBLE:

			return t.types.long_real_size == 8 ? ir_type::F64 : t.module.processor == os::processor_kind::ARM64 ? ir_type::F128 : ir_type::F80;

		case type_kind::FLOAT128:

			return ir_type::F128;

		case type_kind::ENUM:

			return one.entity >= 0 ? lower_type ( t, t.enums [ one.entity ].underlying ) : ir_type::I32;

		default:

			return ir_type::NONE;

	}

}

int32_t code::lower_add ( translation& t, ir_op op, ir_type type, int32_t a, int32_t b, int32_t c ) {

	ir_function* into = lower_function ( t );

	if ( !into || into->values.count ( ) >= IR_MOST_VALUES )
		return -1;

	return ir_add ( *into, op, type, a, b, c );

}

int32_t code::lower_constant ( translation& t, ir_type type, int64_t number ) {

	ir_function* into = lower_function ( t );

	return into ? ir_constant ( *into, type, number ) : -1;

}

int32_t code::lower_real ( translation& t, ir_type type, double value ) {

	ir_function* into = lower_function ( t );

	if ( !into )
		return -1;

	if ( ir_is_long_real ( type ) ) {

		int64_t low = 0;
		int64_t high = 0;

		long_reals_write ( type, long_reals_read ( ir_type::F64, optimize_bits ( ir_type::F64, value ), 0 ), low, high );

		return ir_long_real ( *into, type, low, high );

	}

	return type == ir_type::F32 ? ir_float ( *into, static_cast < float > ( value ) ) : ir_double ( *into, value );

}

int32_t code::lower_symbol ( translation& t, int32_t symbol ) {

	ir_function* into = lower_function ( t );

	return into ? ir_symbol_address ( *into, symbol ) : -1;

}

int32_t code::lower_thread_address ( translation& t, int32_t symbol, int32_t index_symbol ) {

	ir_function* into = lower_function ( t );

	if ( !into )
		return -1;

	int32_t made = ir_add ( *into, ir_op::THREAD_ADDRESS, ir_type::I64 );

	into->values [ made ].number = symbol;
	into->values [ made ].extra = index_symbol;

	return made;

}

void code::lower_align_slot ( translation& t, int32_t slot, int32_t align ) {

	ir_function* into = lower_function ( t );

	if ( into && slot >= 0 )
		into->values [ slot ].extra = align;

}

int32_t code::lower_slot ( translation& t, int64_t size, int32_t align ) {

	ir_function* into = lower_function ( t );

	return into ? ir_slot ( *into, size, align ) : -1;

}

int32_t code::lower_flag ( translation& t, ir_type type ) {

	ir_function* into = lower_function ( t );

	return into ? ir_flag ( *into, type ) : -1;

}

bool code::lower_place_slot ( translation& t, int32_t slot, int32_t address, int64_t room ) {

	ir_function* into = lower_function ( t );

	if ( !into || !ir_can_place ( *into, slot, address, room ) )
		return false;

	ir_place_slot ( *into, slot, address );

	return true;

}

int32_t code::lower_load ( translation& t, ir_type type, int32_t address ) {

	ir_function* into = lower_function ( t );

	return into && address >= 0 ? ir_load ( *into, type, address ) : -1;

}

void code::lower_volatile ( translation& t, int32_t value ) {

	if ( value >= 0 )
		lower_function ( t )->values [ value ].flags |= IR_VOLATILE;

}

void code::lower_ordered ( translation& t, int32_t value ) {

	if ( value >= 0 && t.module.processor == os::processor_kind::ARM64 )
		lower_function ( t )->values [ value ].flags |= IR_VOLATILE | IR_ORDERED;

}

void code::lower_store_ordered ( translation& t, int32_t address, int32_t value ) {

	ir_function* into = lower_function ( t );

	lower_store ( t, address, value );

	if ( into && address >= 0 && value >= 0 )
		lower_ordered ( t, into->values.count ( ) - 1 );

}

void code::lower_store ( translation& t, int32_t address, int32_t value ) {

	ir_function* into = lower_function ( t );

	if ( into && address >= 0 && value >= 0 )
		ir_store ( *into, address, value );

}

void code::lower_copy ( translation& t, int32_t to, int32_t from, int64_t size ) {

	ir_function* into = lower_function ( t );

	if ( into && to >= 0 && from >= 0 && to != from )
		ir_copy_memory ( *into, to, from, size );

}

void code::lower_copy_range ( translation& t, int32_t to, int32_t from, int64_t first, int64_t end ) {

	int32_t target = lower_offset ( t, to, first );

	lower_copy ( t, target, lower_offset ( t, from, first ), end - first );

}

void code::lower_zero ( translation& t, int32_t to, int64_t size ) {

	ir_function* into = lower_function ( t );

	if ( into && to >= 0 )
		ir_zero_memory ( *into, to, size );

}

int32_t code::lower_offset ( translation& t, int32_t address, int64_t offset ) {

	ir_function* into = lower_function ( t );

	return into && address >= 0 ? ir_offset ( *into, address, offset ) : -1;

}

int32_t code::lower_call ( translation& t, ir_type result, int32_t callee, int32_t symbol, const int32_t* arguments, int32_t count ) {

	ir_function* into = lower_function ( t );

	return into ? ir_call ( *into, result, callee, symbol, arguments, count ) : -1;

}

int32_t code::lower_block ( translation& t ) {

	ir_function* into = lower_function ( t );

	return into ? ir_block_add ( *into ) : -1;

}

void code::lower_enter ( translation& t, int32_t block ) {

	ir_function* into = lower_function ( t );

	if ( !into || block < 0 )
		return;

	into->blocks [ block ].guard = t.emissions [ t.emit ].guard;
	ir_block_enter ( *into, block );

}

int32_t code::lower_here ( translation& t ) {

	ir_function* into = lower_function ( t );

	if ( !into )
		return -1;

	if ( !ir_block_open ( *into ) )
		ir_block_enter ( *into, ir_block_add ( *into ) );

	return into->current;

}

void code::lower_jump ( translation& t, int32_t block ) {

	ir_function* into = lower_function ( t );

	if ( into && block >= 0 )
		ir_jump ( *into, block );

}

void code::lower_branch ( translation& t, int32_t condition, int32_t yes, int32_t no ) {

	ir_function* into = lower_function ( t );

	if ( into && condition >= 0 )
		ir_branch ( *into, condition, yes, no );

}

void code::lower_return ( translation& t, int32_t value ) {

	ir_function* into = lower_function ( t );

	if ( into )
		ir_return ( *into, value );

}

int32_t code::lower_phi ( translation& t, ir_type type ) {

	ir_function* into = lower_function ( t );

	return into ? ir_phi ( *into, type ) : -1;

}

void code::lower_phi_add ( translation& t, int32_t phi, int32_t block, int32_t value ) {

	ir_function* into = lower_function ( t );

	if ( into && phi >= 0 )
		ir_phi_add ( *into, phi, block, value );

}

bool code::lower_open ( translation& t ) {

	ir_function* into = lower_function ( t );

	return into && ir_block_open ( *into );

}