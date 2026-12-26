#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/broad_vectors/broad_vectors.h"
#include "code/compile/front/long_doubles/long_doubles.h"
#include "code/compile/front/complex_values/complex_values.h"
#include "code/compile/front/conversions/conversions.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/aggregates/aggregates.h"
#include "code/compile/front/lists/lists.h"
#include "code/compile/front/literals/literals.h"
#include "code/compile/front/member_pointers/member_pointers.h"
#include "code/compile/front/permission/permission.h"
#include "code/compile/front/possible/possible.h"
#include "code/compile/front/plain_c/filling/filling.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/statics/statics.h"
#include "code/compile/front/system_layout/images/images.h"
#include "code/compile/front/system_layout/shared/shared.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/constants/constants.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/declarations/special/special.h"
#include "code/compile/front/expressions/access/access.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/packs/packs.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/bases/bases.h"
#include "code/compile/front/bitfields/bitfields.h"
#include "stock/memory/bytes/bytes.h"

void code::initialize_hold ( translation& t, const init_place& at, int32_t type, bool part ) {

	if ( cleanup_holds ( t ) && at.symbol < 0 && lower_live ( t ) && cleanup_needed ( t, type ) )
		cleanup_hold ( t, initialize_address ( t, at ), type, part, -1 );

}

code::shared_tables code::initialize_enter ( translation& t, const init_place& at, int32_t owner, int32_t base, int64_t offset ) {

	return at.symbol >= 0 ? shared_now ( t ) : shared_enter ( t, owner, base, initialize_address ( t, at ), offset );

}

code::init_place code::initialize_at ( const init_place& base, int64_t offset ) {

	init_place made = base;

	made.offset += offset;
	made.bits = { };

	return made;

}

code::init_place code::initialize_field ( const init_place& base, const field& member ) {

	init_place made = initialize_at ( base, member.offset );

	made.bits = member.bits;

	return made;

}

int32_t code::initialize_address ( translation& t, const init_place& at ) {

	return lower_offset ( t, at.address, at.offset );

}

void code::initialize_zero ( translation& t, const init_place& at, int32_t type, int64_t size ) {

	if ( size <= 0 )
		return;

	if ( at.symbol >= 0 ) {

		member_pointers_store_nulls ( t, at, type, size );

		return;

	}

	if ( at.bits.count > 0 ) {

		operand target;

		target.type = types_builtin ( type_kind::ULLONG );
		target.value = initialize_address ( t, at );
		target.bits = at.bits;
		bitfields_store ( t, target, lower_constant ( t, lower_type ( t, target.type ), 0 ) );

		return;

	}

	lower_zero ( t, initialize_address ( t, at ), size );
	member_pointers_store_nulls ( t, at, type, size );

}

bool code::initialize_is_text ( translation& t, int32_t array, int32_t given ) {

	const type_entry one = types_at ( t.types, array );

	if ( one.kind != type_kind::ARRAY )
		return false;

	type_kind element = types_kind ( t.types, types_unqualified ( t.types, one.base ) );
	bool character = element == type_kind::CHAR || element == type_kind::SCHAR || element == type_kind::UCHAR || element == type_kind::CHAR8 || element == type_kind::WCHAR || element == type_kind::CHAR16 || element == type_kind::CHAR32;

	if ( !character )
		return false;

	if ( given == 0 )
		return true;

	const type_entry source = types_at ( t.types, types_unqualified ( t.types, given ) );

	return source.kind == type_kind::ARRAY && types_builtin_size ( t.types, source.base ) == types_builtin_size ( t.types, one.base );

}

void code::initialize_vfptr ( translation& t, const init_place& at, int32_t type, bool complete ) {

	const type_entry one = types_at ( t.types, type );

	if ( one.kind != type_kind::RECORD || one.entity < 0 || ( t.records [ one.entity ].vfptr == ENTITIES_NO_VFPTR && t.records [ one.entity ].table_offsets.empty ( ) ) )
		return;

	if ( at.symbol < 0 ) {

		calls_store_vfptr ( t, initialize_address ( t, at ), type );

		return;

	}

	int32_t record_index = one.entity;

	if ( t.module.system == os::system_kind::LINUX ) {

		const stock::list < table_place > tables = t.records [ record_index ].tables;

		for ( const table_place& place : tables )
			if ( !place.twin && ( complete || place.vbase < 0 ) )
				initialize_relocate ( t, at.symbol, at.offset + place.offset, images_table ( t, record_index ), place.point );

		return;

	}

	if ( t.records [ record_index ].vfptr != ENTITIES_NO_VFPTR )
		initialize_relocate ( t, at.symbol, at.offset + t.records [ record_index ].vfptr, calls_vtable ( t, record_index ) );

	for ( int32_t k = 0; k < t.records [ record_index ].table_offsets.count ( ); k++ )
		if ( complete || t.records [ record_index ].table_vbases [ k ] < 0 )
			initialize_relocate ( t, at.symbol, at.offset + t.records [ record_index ].table_offsets [ k ], dynamic_secondary_vtable ( t, record_index, k ) );

}

void code::initialize_virtual_bases ( translation& t, const init_place& at, int32_t record_index, int32_t place ) {

	permission_view inside ( t, record_index );
	const stock::list < int32_t > vbases = t.records [ record_index ].vbases;
	const stock::list < int64_t > offsets = t.records [ record_index ].vbase_offsets;

	if ( vbases.empty ( ) )
		return;

	if ( at.symbol >= 0 ) {

		for ( int32_t k = 0; k < t.records [ record_index ].vbptr_offsets.count ( ); k++ )
			initialize_relocate ( t, at.symbol, at.offset + t.records [ record_index ].vbptr_offsets [ k ], bases_vbtable ( t, record_index, k ) );

	} else {

		bases_store_vbptrs ( t, initialize_address ( t, at ), record_index );

	}

	for ( int32_t i = 0; i < vbases.count ( ); i++ ) {

		shared_tables before = initialize_enter ( t, at, record_index, vbases [ i ], offsets [ i ] );

		t.part_of = vbases [ i ];
		initialize_part ( t, initialize_at ( at, offsets [ i ] ), t.records [ vbases [ i ] ].type, place );
		initialize_hold ( t, initialize_at ( at, offsets [ i ] ), t.records [ vbases [ i ] ].type, true );
		shared_leave ( t, before );

	}

}

void code::initialize_part ( translation& t, const init_place& at, int32_t type, int32_t place ) {

	const type_entry one = types_at ( t.types, type );

	if ( one.kind != type_kind::RECORD || one.entity < 0 || t.records [ one.entity ].vbases.empty ( ) ) {

		initialize_default ( t, at, type, place );

		return;

	}

	if ( t.records [ one.entity ].user_constructor ) {

		stock::list < operand > none;

		if ( at.symbol >= 0 ) {

			read_problem ( t, place, "a global of a class with a constructor would need code when the module loads; build it inside a function instead" );

			return;

		}

		t.part_next = true;
		t.unset_next = true;
		initialize_construct ( t, initialize_address ( t, at ), type, none, false, place );

		return;

	}

	int32_t depth = cleanup_depth ( t );

	initialize_bases ( t, at, one.entity, place );
	initialize_vfptr ( t, at, type, false );
	initialize_fields ( t, at, one.entity, 0, false, place );
	cleanup_let_go ( t, depth );

}

void code::initialize_relocate ( translation& t, int32_t symbol, int64_t offset, int32_t target, int64_t addend ) {

	ir_relocation moved;

	moved.offset = offset;
	moved.symbol = target;
	moved.addend = addend;

	for ( int32_t i = t.module.symbols [ symbol ].relocations.count ( ) - 1; i >= 0; i-- )
		if ( t.module.symbols [ symbol ].relocations [ i ].offset == moved.offset )
			t.module.symbols [ symbol ].relocations.remove ( i );

	t.module.symbols [ symbol ].relocations.push ( moved );

}

int32_t code::initialize_constructors ( translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, types_unqualified ( t.types, type ) );
	instances_finish ( t, type );

	if ( one.kind != type_kind::RECORD || one.entity < 0 || !t.records [ one.entity ].user_constructor )
		return -1;

	return scopes_find_here ( t, t.records [ one.entity ].members, names_intern ( t.names, DECLARATIONS_CONSTRUCTOR ) );

}

bool code::initialize_braced_arguments ( translation& t, stock::list < operand >& out ) {

	bool angle = t.in_angle;

	t.in_angle = false;
	t.at++;

	while ( !read_end ( t ) && !read_mark ( t, "}" ) ) {

		if ( read_mark ( t, "{" ) && !read_mark ( t, "...", read_close_of ( t, t.at ) + 1 - t.at ) ) {

			out.push ( expressions_braced ( t ) );

		} else {

			int32_t start = t.at;
			int32_t end = read_element_end ( t, start, false );

			if ( end > start + 1 && piece_mark ( t.tokens [ end - 1 ], "..." ) ) {

				if ( !expressions_expand ( t, start, end, out ) ) {

					t.in_angle = angle;

					return false;

				}

				t.at = end;

			} else {

				operand one = expressions_assignment ( t );

				if ( expressions_is_bad ( one ) ) {

					t.in_angle = angle;

					return false;

				}

				out.push ( one );

			}

		}

		if ( !read_take_mark ( t, "," ) )
			break;

	}

	t.in_angle = angle;

	return read_expect ( t, "}" );

}

bool code::initialize_copy_nontrivial ( translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, types_unqualified ( t.types, type ) );

	if ( one.kind == type_kind::ARRAY )
		return initialize_copy_nontrivial ( t, one.base );

	if ( one.kind != type_kind::RECORD || one.entity < 0 )
		return false;

	int32_t record_index = one.entity;

	if ( t.records [ record_index ].user_copy || t.records [ record_index ].vfptr != ENTITIES_NO_VFPTR || !t.records [ record_index ].vbases.empty ( ) )
		return true;

	if ( t.records [ record_index ].is_union )
		return false;

	for ( int32_t i = 0; i < t.records [ record_index ].bases.count ( ); i++ )
		if ( initialize_copy_nontrivial ( t, t.records [ t.records [ record_index ].bases [ i ] ].type ) )
			return true;

	for ( int32_t i = 0; i < t.records [ record_index ].fields.count ( ); i++ )
		if ( initialize_copy_nontrivial ( t, t.fields [ t.records [ record_index ].fields [ i ] ].type ) )
			return true;

	return false;

}

void code::initialize_copy ( translation& t, int32_t to, const operand& from, int32_t type, int32_t place ) {

	initialize_copy_as ( t, to, from, type, false, place );

}

void code::initialize_copy_part ( translation& t, int32_t to, const operand& from, int32_t type, int32_t place ) {

	initialize_copy_as ( t, to, from, type, true, place );

}

void code::initialize_copy_vbases ( translation& t, int32_t to, const operand& source, int32_t record_index, int32_t place ) {

	permission_view inside ( t, record_index );
	const stock::list < int32_t > vbases = t.records [ record_index ].vbases;
	const stock::list < int64_t > offsets = t.records [ record_index ].vbase_offsets;

	if ( vbases.empty ( ) || !lower_live ( t ) )
		return;

	init_place at;

	at.address = to;
	bases_store_vbptrs ( t, to, record_index );

	for ( int32_t i = 0; i < vbases.count ( ); i++ ) {

		operand part = source;

		part.type = types_qualified ( t.types, t.records [ vbases [ i ] ].type, types_qualifiers ( t.types, source.type ) );
		part.value = bases_vbase_address ( t, source.value, record_index, vbases [ i ] );
		part.lvalue = true;

		shared_tables before = shared_enter ( t, record_index, vbases [ i ], to, offsets [ i ] );

		initialize_copy_part ( t, lower_offset ( t, to, offsets [ i ] ), part, t.records [ vbases [ i ] ].type, place );
		initialize_hold ( t, initialize_at ( at, offsets [ i ] ), part.type, true );
		shared_leave ( t, before );

	}

}

bool code::initialize_in_place ( translation& t, int32_t to, const operand& from ) {

	if ( !from.fresh || !lower_place_slot ( t, from.value, to, scopes_size ( t, from.type ) ) )
		return false;

	cleanup_release ( t, from.value );

	return true;

}

void code::initialize_copy_as ( translation& t, int32_t to, const operand& from, int32_t type, bool part, int32_t place ) {

	int32_t plain = types_unqualified ( t.types, type );
	const type_entry one = types_at ( t.types, plain );
	operand source = convert_address ( t, from );

	if ( expressions_is_bad ( source ) || ( to < 0 && !t.asks_throws ) )
		return;

	if ( !part && ( initialize_in_place ( t, to, source ) || ( source.fresh && to < 0 ) ) )
		return;

	if ( !initialize_copy_nontrivial ( t, plain ) ) {

		lower_copy ( t, to, source.value, scopes_copy_size ( t, plain ) );

		return;

	}

	int32_t depth = cleanup_depth ( t );

	if ( one.kind == type_kind::ARRAY ) {

		int64_t size = scopes_size ( t, one.base );
		init_place at;

		at.address = to;

		for ( int64_t i = 0; i < one.length; i++ ) {

			operand element = source;

			element.type = types_qualified ( t.types, one.base, types_qualifiers ( t.types, one.base ) | types_qualifiers ( t.types, source.type ) );
			element.value = lower_offset ( t, source.value, i * size );
			initialize_copy ( t, lower_offset ( t, to, i * size ), element, one.base, place );
			initialize_hold ( t, initialize_at ( at, i * size ), one.base, false );

		}

		cleanup_let_go ( t, depth );

		return;

	}

	int32_t record_index = one.entity;
	int32_t written = -1;

	if ( t.records [ record_index ].user_copy ) {

		int32_t found = initialize_constructors ( t, plain );
		stock::list < operand > arguments;
		operand callee;

		arguments.push ( source );
		callee.kind = operand_kind::OVERLOADS;
		callee.symbol = found;
		callee.object = to;
		callee.object_type = plain;
		callee.type = types_builtin ( type_kind::VOID );

		int32_t chosen = found >= 0 ? calls_resolve ( t, callee, arguments, place ) : -1;

		if ( chosen < 0 )
			return;

		if ( ( t.functions [ chosen ].flags & FUNCTION_DEFAULTED ) == 0 ) {

			t.part_next = part;
			calls_function ( t, chosen, to, plain, arguments, place );

			return;

		}

		written = chosen;

	}

	source = possible_source ( t, record_index, written, source, false, place );

	if ( !part )
		initialize_copy_vbases ( t, to, source, record_index, place );

	initialize_copy_fields ( t, to, source, record_index, place );
	calls_store_vfptr ( t, to, plain );
	cleanup_let_go ( t, depth );

}

void code::initialize_parts ( translation& t, int32_t record_index, stock::list < object_part >& parts, bool empties ) {

	parts.clear ( );

	for ( int32_t i = 0; i < t.records [ record_index ].bases.count ( ); i++ ) {

		int32_t base = t.records [ record_index ].bases [ i ];
		int32_t type = t.records [ base ].type;
		bool empty = scopes_empty ( t, base );

		if ( t.records [ record_index ].base_virtual [ i ] || ( empty && !( empties && ( initialize_copy_nontrivial ( t, type ) || initialize_assign_nontrivial ( t, type ) || cleanup_needed ( t, type ) ) ) ) )
			continue;

		object_part& made = parts.emplace ( );

		made.offset = t.records [ record_index ].base_offsets [ i ];
		made.type = type;
		made.base = base;
		made.empty = empty;

	}

	for ( int32_t index : t.records [ record_index ].fields ) {

		object_part& made = parts.emplace ( );

		made.offset = t.fields [ index ].offset;
		made.type = t.fields [ index ].type;
		made.bits = t.fields [ index ].bits;
		made.is_mutable = t.fields [ index ].is_mutable;

	}

}

int32_t code::initialize_part_type ( translation& t, const object_part& part, int32_t whole ) {

	uint8_t held = types_qualifiers ( t.types, whole );

	if ( types_is_reference ( t.types, part.type ) || held == 0 )
		return part.type;

	return types_qualified ( t.types, part.type, types_qualifiers ( t.types, part.type ) | ( part.is_mutable ? held & ~TYPES_CONST : held ) );

}

void code::initialize_bases ( translation& t, const init_place& at, int32_t record_index, int32_t place ) {

	permission_view inside ( t, record_index );

	for ( int32_t i = 0; i < t.records [ record_index ].bases.count ( ); i++ ) {

		int32_t base = t.records [ record_index ].bases [ i ];

		if ( t.records [ record_index ].base_virtual [ i ] )
			continue;

		init_place part = initialize_at ( at, t.records [ record_index ].base_offsets [ i ] );
		shared_tables before = initialize_enter ( t, at, record_index, base, t.records [ record_index ].base_offsets [ i ] );

		t.part_of = base;

		if ( initialize_needs_code ( t, t.records [ base ].type ) )
			initialize_part ( t, part, t.records [ base ].type, place );

		initialize_hold ( t, part, t.records [ base ].type, true );
		shared_leave ( t, before );

	}

}

void code::initialize_copy_fields ( translation& t, int32_t to, const operand& source, int32_t record_index, int32_t place ) {

	permission_view inside ( t, record_index );
	stock::list < object_part > members;
	int64_t done = 0;
	int64_t size = scopes_copy_size ( t, t.records [ record_index ].type );
	bool gaps = t.records [ record_index ].vbases.empty ( );
	init_place at;

	at.address = to;
	initialize_parts ( t, record_index, members, true );

	for ( int32_t i = 0; i < members.count ( ); i++ ) {

		bool in_base = members [ i ].base >= 0;

		if ( gaps && !initialize_copy_nontrivial ( t, members [ i ].type ) ) {

			initialize_hold ( t, initialize_at ( at, members [ i ].offset ), members [ i ].type, in_base );

			continue;

		}

		if ( gaps && members [ i ].offset > done )
			lower_copy_range ( t, to, source.value, done, members [ i ].offset );

		operand part = source;

		part.type = initialize_part_type ( t, members [ i ], source.type );
		part.value = lower_offset ( t, source.value, members [ i ].offset );

		const shared_tables before = shared_now ( t );

		if ( in_base ) {

			shared_enter ( t, record_index, members [ i ].base, to, members [ i ].offset );
			initialize_copy_part ( t, lower_offset ( t, to, members [ i ].offset ), part, members [ i ].type, place );

		} else {

			initialize_copy ( t, lower_offset ( t, to, members [ i ].offset ), part, members [ i ].type, place );

		}

		initialize_hold ( t, initialize_at ( at, members [ i ].offset ), members [ i ].type, in_base );
		shared_leave ( t, before );

		if ( members [ i ].empty )
			continue;

		done = members [ i ].offset + ( in_base ? t.records [ members [ i ].base ].nv_size : scopes_size ( t, members [ i ].type ) );

	}

	if ( gaps && size > done )
		lower_copy_range ( t, to, source.value, done, size );

}

bool code::initialize_assign_nontrivial ( translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, types_unqualified ( t.types, type ) );

	if ( one.kind == type_kind::ARRAY )
		return initialize_assign_nontrivial ( t, one.base );

	if ( one.kind != type_kind::RECORD || one.entity < 0 )
		return false;

	int32_t record_index = one.entity;

	if ( t.records [ record_index ].user_assign || t.records [ record_index ].vfptr != ENTITIES_NO_VFPTR || !t.records [ record_index ].vbases.empty ( ) )
		return true;

	if ( t.records [ record_index ].is_union )
		return false;

	for ( int32_t i = 0; i < t.records [ record_index ].bases.count ( ); i++ )
		if ( initialize_assign_nontrivial ( t, t.records [ t.records [ record_index ].bases [ i ] ].type ) )
			return true;

	for ( int32_t i = 0; i < t.records [ record_index ].fields.count ( ); i++ )
		if ( initialize_assign_nontrivial ( t, t.fields [ t.records [ record_index ].fields [ i ] ].type ) )
			return true;

	return false;

}

void code::initialize_assign ( translation& t, const operand& to, const operand& from, int32_t type, int32_t place ) {

	int32_t plain = types_unqualified ( t.types, type );
	const type_entry one = types_at ( t.types, plain );
	operand target = convert_address ( t, to );
	operand source = convert_address ( t, from );

	if ( expressions_is_bad ( target ) || expressions_is_bad ( source ) )
		return;

	if ( !initialize_assign_nontrivial ( t, plain ) ) {

		lower_copy ( t, target.value, source.value, scopes_copy_size ( t, plain ) );

		return;

	}

	if ( one.kind == type_kind::ARRAY ) {

		int64_t size = scopes_size ( t, one.base );

		for ( int64_t i = 0; i < one.length; i++ ) {

			operand left = target;
			operand right = source;

			left.type = one.base;
			left.value = lower_offset ( t, target.value, i * size );
			right.type = types_qualified ( t.types, one.base, types_qualifiers ( t.types, one.base ) | types_qualifiers ( t.types, source.type ) );
			right.value = lower_offset ( t, source.value, i * size );
			initialize_assign ( t, left, right, one.base, place );

		}

		return;

	}

	if ( t.records [ one.entity ].user_assign ) {

		operand pair [ 2 ] = { target, source };
		bool found = false;

		pair [ 0 ].lvalue = true;
		expressions_overloaded ( t, mark_of ( "=" ), pair, 2, place, found );

		return;

	}

	initialize_assign_members ( t, target, possible_source ( t, one.entity, -1, source, true, place ), one.entity, place );

}

void code::initialize_assign_members ( translation& t, const operand& target, const operand& source, int32_t record_index, int32_t place ) {

	permission_view inside ( t, record_index );
	stock::list < object_part > members;
	int64_t done = t.records [ record_index ].vfptr != ENTITIES_NO_VFPTR ? 8 : 0;
	int64_t size = scopes_copy_size ( t, t.records [ record_index ].type );
	const stock::list < int32_t > vbases = t.records [ record_index ].vbases;
	bool gaps = vbases.empty ( );

	for ( int32_t i = 0; i < vbases.count ( ) && lower_live ( t ); i++ ) {

		int32_t direct = t.records [ record_index ].bases.find ( vbases [ i ] );

		if ( t.module.system == os::system_kind::LINUX && ( direct < 0 || !t.records [ record_index ].base_virtual [ direct ] ) )
			continue;

		operand left = target;
		operand right = source;

		left.type = t.records [ vbases [ i ] ].type;
		left.value = bases_vbase_address ( t, target.value, record_index, vbases [ i ] );
		right.type = types_qualified ( t.types, left.type, types_qualifiers ( t.types, source.type ) );
		right.value = bases_vbase_address ( t, source.value, record_index, vbases [ i ] );
		t.part_of = vbases [ i ];
		initialize_assign ( t, left, right, left.type, place );

	}

	initialize_parts ( t, record_index, members, true );

	for ( int32_t i = 0; i < members.count ( ); i++ ) {

		if ( gaps && ( !initialize_assign_nontrivial ( t, members [ i ].type ) || ( !members [ i ].empty && members [ i ].offset + scopes_size ( t, members [ i ].type ) <= done ) ) )
			continue;

		if ( gaps && members [ i ].offset > done )
			lower_copy_range ( t, target.value, source.value, done, members [ i ].offset );

		operand left = target;
		operand right = source;

		left.type = members [ i ].type;
		left.value = lower_offset ( t, target.value, members [ i ].offset );
		right.type = initialize_part_type ( t, members [ i ], source.type );
		right.value = lower_offset ( t, source.value, members [ i ].offset );
		t.part_of = members [ i ].base;
		initialize_assign ( t, left, right, members [ i ].type, place );

		if ( members [ i ].empty )
			continue;

		done = members [ i ].offset + ( members [ i ].base >= 0 ? t.records [ members [ i ].base ].nv_size : scopes_size ( t, members [ i ].type ) );

	}

	if ( gaps && size > done )
		lower_copy_range ( t, target.value, source.value, done, size );

}

void code::initialize_inherited ( translation& t, const init_place& at, int32_t record_index, int32_t constructor, stock::list < operand >& arguments, int32_t place ) {

	permission_view inside ( t, record_index );

	int32_t owner = t.functions [ constructor ].record;

	for ( int32_t i = 0; i < t.records [ record_index ].bases.count ( ); i++ ) {

		int32_t base = t.records [ record_index ].bases [ i ];
		int32_t type = t.records [ base ].type;
		init_place part = initialize_at ( at, t.records [ record_index ].base_offsets [ i ] );
		shared_tables before = initialize_enter ( t, at, record_index, base, t.records [ record_index ].base_offsets [ i ] );

		t.part_of = base;

		if ( base == owner ) {

			t.part_next = true;
			calls_function ( t, constructor, initialize_address ( t, part ), type, arguments, place );

		} else if ( scopes_is_base ( t, base, owner ) ) {

			initialize_inherited ( t, part, base, constructor, arguments, place );

		} else if ( !t.records [ record_index ].base_virtual [ i ] && initialize_needs_code ( t, type ) ) {

			initialize_part ( t, part, type, place );

		}

		if ( !t.records [ record_index ].base_virtual [ i ] )
			initialize_hold ( t, part, type, true );

		shared_leave ( t, before );

	}

	calls_store_vfptr ( t, initialize_address ( t, at ), t.records [ record_index ].type );
	initialize_fields ( t, at, record_index, 0, false, place );

}

bool code::initialize_copies ( translation& t, int32_t constructor ) {

	const function& one = t.functions [ constructor ];
	const type_entry shape = types_at ( t.types, one.type );

	return shape.count > 0 && types_unqualified ( t.types, types_referred ( t.types, t.types.lists [ shape.first ] ) ) == t.records [ one.record ].type;

}

bool code::initialize_nearer ( translation& t, int32_t constructors, int32_t plain, const operand& value, bool allow_explicit, int32_t place ) {

	if ( constructors < 0 )
		return false;

	bool converting = t.converting;
	int64_t offset = 0;

	t.converting = !allow_explicit;

	int32_t chosen = possible_resolved ( t, constructors, possible_value ( t, plain ), &value, 1, place );

	t.converting = converting;

	if ( chosen < 0 || t.functions [ chosen ].record != types_at ( t.types, plain ).entity )
		return false;

	const type_entry shape = types_at ( t.types, t.functions [ chosen ].type );
	int32_t taken = shape.count > 0 ? types_unqualified ( t.types, types_referred ( t.types, t.types.lists [ shape.first ] ) ) : 0;

	if ( taken == 0 || !types_is_record ( t.types, taken ) || convert_same_unqualified ( t, taken, plain ) )
		return false;

	return convert_same_unqualified ( t, taken, value.type ) || ( convert_base_offset ( t, value.type, taken, false, offset ) && convert_base_offset ( t, taken, plain, false, offset ) );

}

bool code::initialize_greedy ( translation& t, int32_t constructors, int32_t plain, const operand& value, bool allow_explicit, int32_t place ) {

	bool open = false;

	if ( !value.lvalue || value.fresh || ( types_qualifiers ( t.types, value.type ) & TYPES_CONST ) != 0 || constructors < 0 || t.records [ types_at ( t.types, plain ).entity ].user_copy )
		return false;

	for ( int32_t walk = constructors; walk >= 0 && !open; walk = t.symbols [ walk ].next )
		open = t.symbols [ walk ].kind == symbol_kind::TEMPLATE;

	if ( !open )
		return false;

	bool converting = t.converting;

	t.converting = !allow_explicit;

	int32_t chosen = possible_resolved ( t, constructors, possible_value ( t, plain ), &value, 1, place );

	t.converting = converting;

	if ( chosen < 0 || t.functions [ chosen ].template_index < 0 )
		return false;

	const type_entry shape = types_at ( t.types, t.functions [ chosen ].type );
	int32_t taken = shape.count > 0 ? t.types.lists [ shape.first ] : 0;

	return types_kind ( t.types, taken ) == type_kind::REFERENCE && ( types_qualifiers ( t.types, types_referred ( t.types, taken ) ) & TYPES_CONST ) == 0 && convert_same_unqualified ( t, types_referred ( t.types, taken ), plain );

}

code::operand code::initialize_as_class ( translation& t, int32_t type, const operand& value, bool allow_explicit, int32_t place ) {

	const type_entry given = types_at ( t.types, types_unqualified ( t.types, value.type ) );
	int32_t plain = types_unqualified ( t.types, type );
	int32_t constructors = initialize_constructors ( t, plain );
	int64_t slice = 0;

	if ( given.kind != type_kind::RECORD || value.kind == operand_kind::BRACED || convert_same_unqualified ( t, value.type, plain ) )
		return value;

	if ( value.kind == operand_kind::ADDRESS && convert_base_offset ( t, value.type, plain, false, slice ) ) {

		if ( t.records [ types_at ( t.types, plain ).entity ].user_copy || initialize_nearer ( t, constructors, plain, value, allow_explicit, place ) )
			return value;

		operand part = value;

		part.value = convert_base_address ( t, value.value, value.type, plain );
		part.type = types_qualified ( t.types, plain, types_qualifiers ( t.types, value.type ) );
		part.fresh = false;

		return part;

	}

	bool converting = t.converting;

	t.converting = !allow_explicit;

	int32_t constructor = possible_resolved ( t, constructors, possible_value ( t, plain ), &value, 1, place );

	t.converting = converting;

	int32_t conversion = constructor >= 0 && !initialize_copies ( t, constructor ) ? -1 : conversions_find ( t, value, plain, conversion_result::VALUE, allow_explicit );

	return conversion < 0 ? value : initialize_as_class ( t, type, conversions_call ( t, value, conversion, place ), allow_explicit, place );

}

bool code::initialize_one_value ( translation& t, operand& out ) {

	bool assigned = read_take_mark ( t, "=" );

	if ( read_mark ( t, "{" ) ) {

		bool single = !read_mark ( t, "}", 1 ) && !read_mark ( t, "{", 1 ) && !read_mark ( t, ".", 1 ) && piece_mark ( t.tokens [ read_element_end ( t, t.at + 1, false ) ], "}" );

		if ( !single ) {

			out = expressions_braced ( t );

			return true;

		}

		t.at++;
		out = expressions_assignment ( t );
		read_expect ( t, "}" );

		return true;

	}

	if ( assigned ) {

		out = expressions_assignment ( t );

		return true;

	}

	if ( !read_take_mark ( t, "(" ) )
		return false;

	out = expressions_parse ( t );
	read_expect ( t, ")" );

	return true;

}

bool code::initialize_construct ( translation& t, int32_t address, int32_t type, stock::list < operand >& arguments, bool copying, int32_t place ) {

	int32_t plain = types_unqualified ( t.types, type );
	int32_t record_index = types_at ( t.types, plain ).entity;
	int32_t found = initialize_constructors ( t, plain );
	bool part = t.part_next;
	bool unset = t.unset_next;
	int32_t flag = t.flag_next;
	init_place at;

	at.address = address;
	t.part_next = false;
	t.unset_next = false;
	t.flag_next = -1;

	for ( const operand& one : arguments )
		if ( expressions_is_bad ( one ) )
			return false;

	if ( arguments.count ( ) == 1 )
		arguments [ 0 ] = initialize_as_class ( t, plain, arguments [ 0 ], !copying, place );

	if ( arguments.count ( ) == 1 && arguments [ 0 ].kind != operand_kind::BRACED && convert_same_unqualified ( t, arguments [ 0 ].type, plain ) && !initialize_greedy ( t, found, plain, arguments [ 0 ], !copying, place ) ) {

		initialize_copy_as ( t, address, arguments [ 0 ], plain, part, place );

		return true;

	}

	if ( found < 0 ) {

		read_problem ( t, place, "this class has no constructor that takes these values" );

		return false;

	}

	operand callee;

	callee.kind = operand_kind::OVERLOADS;
	callee.symbol = found;
	callee.object = address;
	callee.object_type = plain;
	callee.type = types_builtin ( type_kind::VOID );

	int32_t chosen = -1;

	if ( copying ) {

		bool converting = t.converting;
		int32_t failures = t.quiet_failures;

		t.converting = true;
		t.quiet++;
		chosen = calls_resolve ( t, callee, arguments, place );
		t.quiet--;
		t.quiet_failures = failures;
		t.converting = converting;

		if ( chosen < 0 ) {

			t.quiet++;
			chosen = calls_resolve ( t, callee, arguments, place );
			t.quiet--;
			t.quiet_failures = failures;

			if ( chosen >= 0 && ( t.functions [ chosen ].flags & FUNCTION_EXPLICIT ) ) {

				read_problem ( t, place, "the constructor that takes this value is explicit, so = does not use it; write the type with ( ) or { } around the value" );

				return false;

			}

			chosen = calls_resolve ( t, callee, arguments, place );

		}

	} else {

		chosen = calls_resolve ( t, callee, arguments, place );

	}

	if ( chosen < 0 )
		return false;

	int32_t depth = cleanup_depth ( t );

	if ( t.functions [ chosen ].record != record_index ) {

		if ( !part )
			initialize_virtual_bases ( t, at, record_index, place );

		initialize_inherited ( t, at, record_index, chosen, arguments, place );
		cleanup_let_go ( t, depth );

		return true;

	}

	if ( t.functions [ chosen ].flags & FUNCTION_DEFAULTED ) {

		if ( arguments.empty ( ) ) {

			if ( !unset )
				initialize_zero ( t, at, plain, part ? t.records [ record_index ].nv_size : scopes_copy_size ( t, plain ) );

			if ( !part )
				initialize_virtual_bases ( t, at, record_index, place );

			initialize_bases ( t, at, record_index, place );
			calls_store_vfptr ( t, address, plain );
			initialize_fields ( t, at, record_index, 0, false, place );

		} else if ( !t.records [ record_index ].vbases.empty ( ) ) {

			initialize_copy_as ( t, address, arguments [ 0 ], plain, part, place );

		} else {

			int32_t taken = t.types.lists [ types_at ( t.types, t.functions [ chosen ].type ).first ];
			int32_t source = calls_pass ( t, arguments [ 0 ], taken, place );

			lower_copy ( t, address, source, scopes_copy_size ( t, plain ) );
			calls_store_vfptr ( t, address, plain );

		}

		cleanup_let_go ( t, depth );

		return true;

	}

	t.part_next = part;
	t.flag_next = flag;
	calls_function ( t, chosen, address, plain, arguments, place );

	return true;

}

int32_t code::initialize_set_member ( const translation& t, int32_t record_index ) {

	const record& whole = t.records [ record_index ];

	for ( int32_t i = 0; i < whole.fields.count ( ); i++ ) {

		const field& one = t.fields [ whole.fields [ i ] ];

		if ( one.init_first >= 0 || ( one.name < 0 && types_is_record ( t.types, one.type ) && initialize_set_member ( t, types_at ( t.types, one.type ).entity ) >= 0 ) )
			return i;

	}

	return -1;

}

bool code::initialize_needs_code ( translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, type );

	if ( types_is_reference ( t.types, type ) )
		return true;

	if ( one.kind == type_kind::ARRAY )
		return initialize_needs_code ( t, one.base );

	if ( one.kind != type_kind::RECORD )
		return false;

	const record& made = t.records [ one.entity ];

	if ( made.user_constructor || made.vfptr != ENTITIES_NO_VFPTR || !made.vbases.empty ( ) )
		return true;

	if ( made.is_union )
		return initialize_set_member ( t, one.entity ) >= 0;

	for ( int32_t base : made.bases )
		if ( initialize_needs_code ( t, t.records [ base ].type ) )
			return true;

	for ( int32_t index : made.fields )
		if ( t.fields [ index ].init_first >= 0 || initialize_needs_code ( t, t.fields [ index ].type ) )
			return true;

	return false;

}

void code::initialize_member ( translation& t, const init_place& at, int32_t record_index, int32_t field_index, int32_t place ) {

	const field one = t.fields [ field_index ];
	init_place inner = initialize_field ( at, one );
	replay_state before;
	int32_t this_value = -1;
	int32_t this_type = 0;

	templates_save ( t, before );

	if ( t.emit >= 0 ) {

		this_value = t.emissions [ t.emit ].this_value;
		this_type = t.emissions [ t.emit ].this_type;

		if ( at.symbol < 0 ) {

			t.emissions [ t.emit ].this_value = initialize_address ( t, at );
			t.emissions [ t.emit ].this_type = types_pointer ( t.types, t.records [ record_index ].type );

		}

	}

	t.current = t.records [ record_index ].members;
	t.at = one.init_first;
	t.owner.kind = owner_kind::FIELD;
	t.owner.index = field_index;
	t.owner.name = one.name;

	if ( read_mark ( t, "{" ) ) {

		aggregates_braced ( t, inner, one.type, place );

	} else {

		operand value = expressions_assignment ( t );

		if ( !expressions_is_bad ( value ) )
			initialize_from ( t, inner, one.type, value, one.place );

	}

	if ( t.emit >= 0 ) {

		t.emissions [ t.emit ].this_value = this_value;
		t.emissions [ t.emit ].this_type = this_type;

	}

	templates_restore ( t, before );

}

void code::initialize_fields ( translation& t, const init_place& at, int32_t record_index, int32_t first_field, bool zeroed, int32_t place ) {

	initialize_fields_between ( t, at, record_index, first_field, t.records [ record_index ].fields.count ( ), zeroed, place );

}

void code::initialize_fields_between ( translation& t, const init_place& at, int32_t record_index, int32_t first_field, int32_t end_field, bool zeroed, int32_t place ) {

	permission_view inside ( t, record_index );
	stock::list < int32_t > fields = t.records [ record_index ].fields;

	if ( t.records [ record_index ].is_union ) {

		int32_t chosen = initialize_set_member ( t, record_index );

		if ( first_field > 0 || ( chosen < 0 && !zeroed ) )
			return;

		first_field = chosen < 0 ? 0 : chosen;
		end_field = first_field + 1;

	}

	for ( int32_t i = first_field; i < end_field && i < fields.count ( ); i++ ) {

		const field one = t.fields [ fields [ i ] ];

		if ( one.init_first >= 0 ) {

			initialize_member ( t, at, record_index, fields [ i ], place );

		} else if ( types_is_reference ( t.types, one.type ) ) {

			stock::writer message;

			message.add ( "the reference member " ).add ( names_letters ( t.names, one.name ) ).add ( " needs a value to refer to" );
			read_problem ( t, place, message );

		} else if ( zeroed ) {

			initialize_zero ( t, initialize_field ( at, one ), one.type, scopes_size ( t, one.type ) );

			if ( initialize_needs_code ( t, one.type ) )
				initialize_default ( t, initialize_at ( at, one.offset ), one.type, place );

		} else if ( initialize_needs_code ( t, one.type ) ) {

			initialize_default ( t, initialize_at ( at, one.offset ), one.type, place );

		}

		if ( !t.records [ record_index ].is_union )
			initialize_hold ( t, initialize_field ( at, one ), one.type, false );

	}

}

void code::initialize_default ( translation& t, const init_place& at, int32_t type, int32_t place ) {

	const type_entry one = types_at ( t.types, type );

	if ( !initialize_needs_code ( t, type ) )
		return;

	if ( one.kind == type_kind::RECORD && t.records [ one.entity ].user_constructor ) {

		stock::list < operand > none;

		if ( at.symbol >= 0 ) {

			read_problem ( t, place, "a global of a class with a constructor would need code when the module loads; build it inside a function instead" );

			return;

		}

		t.unset_next = true;
		initialize_construct ( t, initialize_address ( t, at ), type, none, false, place );

		return;

	}

	int32_t depth = cleanup_depth ( t );

	if ( one.kind == type_kind::RECORD ) {

		initialize_virtual_bases ( t, at, one.entity, place );
		initialize_bases ( t, at, one.entity, place );
		initialize_vfptr ( t, at, type, true );
		initialize_fields ( t, at, one.entity, 0, false, place );
		cleanup_let_go ( t, depth );

		return;

	}

	if ( one.kind != type_kind::ARRAY )
		return;

	int64_t size = scopes_size ( t, one.base );

	if ( at.symbol >= 0 || one.length <= INITIALIZE_LOOP_ELEMENTS || !lower_live ( t ) ) {

		for ( int64_t i = 0; i < one.length; i++ ) {

			initialize_default ( t, initialize_at ( at, i * size ), one.base, place );
			initialize_hold ( t, initialize_at ( at, i * size ), one.base, false );

		}

		cleanup_let_go ( t, depth );

		return;

	}

	int32_t start = initialize_address ( t, at );
	int32_t counter = lower_slot ( t, 8, 8 );
	int32_t head = lower_block ( t );
	int32_t body = lower_block ( t );
	int32_t done = lower_block ( t );

	lower_store ( t, counter, lower_constant ( t, ir_type::I64, 0 ) );
	lower_jump ( t, head );
	lower_enter ( t, head );

	int32_t index = lower_load ( t, ir_type::I64, counter );

	lower_branch ( t, lower_add ( t, ir_op::LT_U, ir_type::B, index, lower_constant ( t, ir_type::I64, one.length ) ), body, done );
	lower_enter ( t, body );

	init_place element;

	cleanup_hold_elements ( t, start, one.base, counter );
	element.address = lower_add ( t, ir_op::ADD, ir_type::I64, start, lower_add ( t, ir_op::MUL, ir_type::I64, lower_load ( t, ir_type::I64, counter ), lower_constant ( t, ir_type::I64, size ) ) );
	initialize_default ( t, element, one.base, place );
	cleanup_let_go ( t, depth );
	lower_store ( t, counter, lower_add ( t, ir_op::ADD, ir_type::I64, lower_load ( t, ir_type::I64, counter ), lower_constant ( t, ir_type::I64, 1 ) ) );
	lower_jump ( t, head );
	lower_enter ( t, done );

}

void code::initialize_value ( translation& t, const init_place& at, int32_t type, int32_t place ) {

	stock::list < operand > none;

	if ( at.symbol < 0 && initialize_constructors ( t, type ) >= 0 ) {

		initialize_construct ( t, initialize_address ( t, at ), type, none, false, place );

		return;

	}

	initialize_zero ( t, at, type, scopes_copy_size ( t, type ) );
	initialize_default ( t, at, type, place );

}

void code::initialize_write_long ( translation& t, int32_t type, const operand& value, uint8_t* bytes ) {

	int64_t parts [ 2 ] = { 0, 0 };
	operand held = value;

	held.type = type;
	longs_bits ( t, held, parts [ 0 ], parts [ 1 ] );
	stock::bytes_copy ( bytes, parts, 16 );

}

void code::initialize_write_number ( translation& t, int32_t type, const operand& value, uint8_t* bytes ) {

	int64_t size = scopes_size ( t, type );
	int64_t numbers [ 2 ] = { value.number, value.number < 0 ? -1 : 0 };
	float narrow = static_cast < float > ( value.real );

	if ( !types_is_floating ( t.types, type ) )
		stock::bytes_copy ( bytes, numbers, size );
	else if ( size == 4 )
		stock::bytes_copy ( bytes, &narrow, 4 );
	else if ( longs_is ( t, type ) )
		initialize_write_long ( t, type, value, bytes );
	else
		stock::bytes_copy ( bytes, &value.real, 8 );

}

bool code::initialize_constant ( translation& t, const init_place& at, int32_t type, const operand& given, int32_t place ) {

	ir_symbol& data = t.module.symbols [ at.symbol ];
	int32_t plain = types_unqualified ( t.types, type );
	const type_entry one = types_at ( t.types, plain );
	int64_t size = scopes_size ( t, plain );

	if ( types_is_reference ( t.types, plain ) )
		return initialize_constant_reference ( t, at, plain, given, place );

	if ( at.offset < 0 || size < 0 || at.offset + ( at.bits.count > 0 ? at.bits.bytes : size ) > data.bytes.count ( ) )
		return false;

	if ( one.kind == type_kind::ARRAY && given.kind == operand_kind::ADDRESS && given.global >= 0 && types_kind ( t.types, given.type ) == type_kind::ARRAY ) {

		const ir_symbol& source = t.module.symbols [ given.global ];
		int64_t amount = source.bytes.count ( ) - given.number;

		if ( amount > size )
			amount = size;

		if ( amount > 0 && given.number >= 0 && source.relocations.empty ( ) && initialize_is_text ( t, plain, given.type ) ) {

			stock::list < uint8_t > copied;

			copied.add ( source.bytes.data ( ) + given.number, static_cast < int32_t > ( amount ) );
			stock::bytes_copy ( t.module.symbols [ at.symbol ].bytes.data ( ) + at.offset, copied.data ( ), amount );

			return true;

		}

	}

	if ( types_is_record ( t.types, plain ) || one.kind == type_kind::ARRAY ) {

		read_problem ( t, place, "a global needs a constant initializer; no code runs when a module loads" );

		return false;

	}

	operand value = convert_to ( t, given, plain, place, false );

	if ( expressions_is_bad ( value ) )
		return false;

	if ( value.kind != operand_kind::CONSTANT ) {

		read_problem ( t, place, "a global needs a constant initializer; no code runs when a module loads" );

		return false;

	}

	uint8_t* bytes = t.module.symbols [ at.symbol ].bytes.data ( ) + at.offset;
	int64_t second = one.kind == type_kind::MEMBER && member_pointers_doubled ( t ) ? value.number * 2 : value.number;

	if ( value.global >= 0 ) {

		ir_relocation moved;

		moved.offset = at.offset;
		moved.symbol = value.global;
		moved.addend = one.kind == type_kind::MEMBER ? 0 : value.number;
		t.module.symbols [ at.symbol ].relocations.push ( moved );
		stock::bytes_zero ( bytes, size );

		if ( size == 16 )
			stock::bytes_copy ( bytes + 8, &second, 8 );

		return true;

	}

	if ( at.bits.count > 0 ) {

		bitfields_write_constant ( bytes, at.bits, value.number );

		return true;

	}

	if ( one.kind == type_kind::MEMBER && size == 16 ) {

		stock::bytes_copy ( bytes + 8, &second, 8 );

		return true;

	}

	initialize_write_number ( t, plain, value, bytes );

	return true;

}

bool code::initialize_constant_reference ( translation& t, const init_place& at, int32_t type, const operand& value, int32_t place ) {

	int64_t offset = 0;

	if ( !initialize_reference_fits ( t, type, value, place ) )
		return false;

	if ( value.kind != operand_kind::ADDRESS || value.global < 0 || convert_virtual_path ( t, value.type, types_referred ( t.types, type ) ) ) {

		read_problem ( t, place, "a global reference needs a global to refer to" );

		return false;

	}

	convert_base_offset ( t, value.type, types_referred ( t.types, type ), false, offset );
	initialize_relocate ( t, at.symbol, at.offset, value.global );
	t.module.symbols [ at.symbol ].relocations.back ( ).addend = value.number + offset;

	return true;

}

bool code::initialize_reference_fits ( translation& t, int32_t type, const operand& value, int32_t place ) {

	int32_t referred = types_referred ( t.types, type );
	bool plain = types_kind ( t.types, type ) == type_kind::REFERENCE && !types_is_const ( t.types, referred );
	int64_t offset = 0;

	if ( expressions_is_bad ( value ) )
		return false;

	if ( plain && value.bits.count > 0 ) {

		read_problem ( t, place, "a reference that is not const cannot refer to a bit-field" );

		return false;

	}

	if ( value.kind == operand_kind::ADDRESS && ( convert_same_unqualified ( t, value.type, referred ) || convert_base_offset ( t, value.type, referred, false, offset ) ) ) {

		if ( types_is_const ( t.types, value.type ) && !types_is_const ( t.types, referred ) ) {

			read_problem ( t, place, "this reference would drop const" );

			return false;

		}

		if ( !plain || value.lvalue )
			return true;

		read_problem ( t, place, "a reference that is not const cannot bind to a temporary" );

		return false;

	}

	if ( plain )
		read_problem ( t, place, "a reference that is not const needs a value of its own type" );

	return !plain;

}

int32_t code::initialize_reference ( translation& t, int32_t type, const operand& given, bool keeps, int32_t place ) {

	int32_t referred = types_referred ( t.types, type );
	int64_t offset = 0;

	if ( given.kind == operand_kind::OVERLOADS && !given.through && types_kind ( t.types, referred ) == type_kind::FUNCTION ) {

		operand pointer = convert_to ( t, given, types_pointer ( t.types, referred ), place, false );

		return expressions_is_bad ( pointer ) ? -1 : convert_materialize ( t, pointer );

	}

	operand value = conversions_refer ( t, given, type, place );

	if ( !initialize_reference_fits ( t, type, value, place ) )
		return -1;

	if ( value.bits.count > 0 )
		return initialize_reference ( t, type, convert_value ( t, value ), keeps, place );

	if ( value.named >= 0 && convert_same_unqualified ( t, value.type, referred ) )
		return convert_address ( t, value ).value;

	if ( value.kind == operand_kind::ADDRESS && convert_same_unqualified ( t, value.type, referred ) ) {

		if ( value.fresh && keeps )
			cleanup_keep ( t, value.value, referred );

		return value.value;

	}

	if ( value.kind == operand_kind::ADDRESS && convert_base_offset ( t, value.type, referred, false, offset ) ) {

		if ( value.fresh && keeps )
			cleanup_keep ( t, value.value, value.type );

		return convert_base_address ( t, value.value, value.type, referred );

	}

	operand temporary = expressions_temporary ( t, referred, place );

	if ( expressions_is_bad ( temporary ) )
		return -1;

	init_place at;

	at.address = temporary.value;
	initialize_from ( t, at, temporary.type, value, place );

	if ( keeps )
		cleanup_push ( t, temporary.value, temporary.type );
	else
		cleanup_temporary ( t, temporary.value, temporary.type );

	return temporary.value;

}

void code::initialize_from ( translation& t, const init_place& at, int32_t type, const operand& value, int32_t place ) {

	if ( expressions_is_bad ( value ) )
		return;

	if ( at.symbol >= 0 ) {

		initialize_constant ( t, at, type, value, place );

		return;

	}

	if ( types_is_reference ( t.types, type ) ) {

		int32_t address = initialize_address ( t, at );

		lower_store ( t, address, initialize_reference ( t, type, value, true, place ) );

		return;

	}

	const type_entry one = types_at ( t.types, types_unqualified ( t.types, type ) );

	if ( one.kind == type_kind::RECORD ) {

		operand settled = broad_vectors_as_value ( t, type ) ? convert_to ( t, value, type, place, false ) : initialize_as_class ( t, type, value, false, place );

		if ( expressions_is_bad ( settled ) )
			return;

		if ( ( settled.kind == operand_kind::ADDRESS || settled.kind == operand_kind::VALUE ) && convert_same_unqualified ( t, settled.type, type ) ) {

			initialize_copy ( t, initialize_address ( t, at ), settled, type, place );

			return;

		}

	}

	if ( one.kind == type_kind::RECORD && t.records [ one.entity ].user_constructor ) {

		stock::list < operand > arguments;

		arguments.push ( value );
		initialize_construct ( t, initialize_address ( t, at ), type, arguments, true, place );

		return;

	}

	if ( one.kind == type_kind::ARRAY && value.kind == operand_kind::ADDRESS && value.global >= 0 && initialize_is_text ( t, types_unqualified ( t.types, type ), value.type ) ) {

		int64_t size = scopes_size ( t, type );
		int64_t given = scopes_size ( t, value.type );

		if ( t.c_year > 0 && given - scopes_size ( t, one.base ) == size )
			given = size;

		if ( given > size ) {

			read_problem ( t, place, "the string is longer than the array" );

			return;

		}

		int32_t address = initialize_address ( t, at );

		lower_copy ( t, address, value.value, given );

		if ( given < size )
			lower_zero ( t, lower_offset ( t, address, given ), size - given );

		return;

	}

	expressions_store ( t, initialize_address ( t, at ), type, at.bits, value, place );

}

void code::initialize_local ( translation& t, int32_t address, int32_t type, int32_t place ) {

	init_place at;

	at.address = address;
	at.keeps = true;

	bool given = read_mark ( t, "=" ) || read_mark ( t, "{" ) || read_mark ( t, "(" );

	if ( given && lists_element ( t, type ) == 0 && initialize_constructors ( t, type ) >= 0 ) {

		stock::list < operand > arguments;
		bool copying = read_take_mark ( t, "=" );

		if ( copying && !read_mark ( t, "{" ) ) {

			initialize_from ( t, at, type, expressions_assignment ( t ), place );

			return;

		}

		if ( read_mark ( t, "{" ) ) {

			if ( !lists_arguments ( t, type, arguments ) )
				return;

		} else if ( !expressions_arguments ( t, arguments ) ) {

			return;

		}

		initialize_construct ( t, address, type, arguments, copying, place );

		return;

	}

	if ( read_take_mark ( t, "=" ) ) {

		if ( read_mark ( t, "{" ) )
			aggregates_braced ( t, at, type, place );
		else
			initialize_from ( t, at, type, expressions_assignment ( t ), place );

		return;

	}

	if ( read_mark ( t, "{" ) ) {

		aggregates_braced ( t, at, type, place );

		return;

	}

	if ( read_mark ( t, "(" ) ) {

		stock::list < operand > arguments;

		if ( !expressions_arguments ( t, arguments ) )
			return;

		aggregates_values ( t, at, type, arguments, place );

		return;

	}

	initialize_default ( t, at, type, place );

}

bool code::initialize_global_held ( translation& t, int32_t symbol, int32_t type, int32_t start, int32_t place ) {

	int32_t referred = types_referred ( t.types, type );
	int32_t failures = t.quiet_failures;
	operand value;

	t.at = start;
	t.quiet++;

	bool given = initialize_one_value ( t, value ) && !expressions_is_bad ( value );
	bool passed = given && value.kind == operand_kind::ADDRESS && !value.fresh && convert_same_unqualified ( t, value.type, referred );

	t.quiet--;
	t.quiet_failures = failures;

	if ( !given || passed )
		return false;

	int32_t holder = statics_held ( t, symbol, referred );

	t.at = start;

	if ( !initialize_global ( t, holder, referred, place ) )
		return false;

	t.module.symbols [ symbol ].bytes.fill ( 8, 0 );
	t.module.symbols [ symbol ].relocations.clear ( );
	t.module.symbols [ symbol ].relocations.push ( { 0, holder, 0 } );

	return true;

}

bool code::initialize_global ( translation& t, int32_t symbol, int32_t type, int32_t place ) {

	int64_t size = scopes_size ( t, type );

	if ( size < 0 ) {

		scopes_complete ( t, type, place );

		return false;

	}

	ir_symbol& data = t.module.symbols [ symbol ];

	data.bytes.fill ( static_cast < int32_t > ( size ), 0 );
	data.size = size;
	data.align = scopes_align ( t, type );
	data.defined = true;
	data.kind = types_is_const ( t.types, type ) ? ir_symbol_kind::READ_ONLY : ir_symbol_kind::DATA;

	init_place at;
	bool discard = t.discard;
	bool previewing = t.previewing;
	int32_t emit = t.emit;
	int32_t start = t.at;
	int32_t failures = t.quiet_failures;

	at.symbol = symbol;
	member_pointers_store_nulls ( t, at, type, size );
	t.discard = true;
	t.previewing = true;
	t.emit = -1;
	t.quiet++;

	if ( read_take_mark ( t, "=" ) ) {

		if ( read_mark ( t, "{" ) )
			aggregates_braced ( t, at, type, place );
		else
			initialize_from ( t, at, type, expressions_assignment ( t ), place );

	} else if ( read_mark ( t, "{" ) ) {

		aggregates_braced ( t, at, type, place );

	} else if ( read_mark ( t, "(" ) ) {

		stock::list < operand > arguments;

		if ( expressions_arguments ( t, arguments ) )
			aggregates_values ( t, at, type, arguments, place );

	} else {

		initialize_default ( t, at, type, place );

	}

	bool written = t.quiet_failures == failures;

	t.quiet_failures = failures;
	written = written || ( types_is_reference ( t.types, type ) && initialize_global_held ( t, symbol, type, start, place ) );
	t.discard = discard;
	t.emit = emit;
	t.quiet--;

	written = written || constants_global ( t, symbol, type, start, place );
	t.previewing = previewing;

	if ( !written ) {

		stock::writer message;

		message.add ( "a global needs a constant initializer; no code runs when a module loads" );

		if ( !t.evaluated_why.empty ( ) )
			message.add ( ": the initializer " ).add ( t.evaluated_why );

		read_problem ( t, place, message );

		return false;

	}

	ir_symbol& done = t.module.symbols [ symbol ];
	bool zero = done.relocations.empty ( );

	for ( int32_t i = 0; zero && i < done.bytes.count ( ); i++ )
		zero = done.bytes [ i ] == 0;

	if ( zero && done.kind == ir_symbol_kind::DATA ) {

		done.kind = ir_symbol_kind::ZEROED;
		done.bytes.clear ( );

	}

	return true;

}

int64_t code::initialize_unsized_length ( translation& t, int32_t type ) {

	int64_t length = -1;

	if ( read_mark ( t, "=" ) && read_mark ( t, "{", 1 ) ) {

		t.at++;
		length = t.c_year > 0 ? c_fill_length ( t, type ) : initialize_count ( t, types_at ( t.types, types_unqualified ( t.types, type ) ).base );
		t.at--;

	} else if ( read_mark ( t, "{" ) ) {

		length = initialize_count ( t, types_at ( t.types, types_unqualified ( t.types, type ) ).base );

	} else if ( read_mark ( t, "=" ) && read_peek ( t, 1 ).kind == token_kind::STRING ) {

		length = initialize_text_length ( t, t.at + 1 );

	}

	return length;

}

int64_t code::initialize_text_length ( const translation& t, int32_t start ) {

	literal_encoding encoding = literal_encoding::PLAIN;
	int64_t length = 1;

	for ( int32_t k = start; k < t.token_count && t.tokens [ k ].kind == token_kind::STRING; k++ )
		if ( encoding == literal_encoding::PLAIN )
			encoding = literals_encoding_of ( t.tokens [ k ].letters, t.tokens [ k ].size );

	for ( int32_t k = start; k < t.token_count && t.tokens [ k ].kind == token_kind::STRING; k++ )
		length += literals_units ( t.tokens [ k ].letters, t.tokens [ k ].size, encoding, t.types.wide_size );

	return length;

}

int64_t code::initialize_count ( translation& t, int32_t element ) {

	int32_t close = read_close_of ( t, t.at );
	const type_entry one = types_at ( t.types, types_unqualified ( t.types, element ) );
	bool holds = one.kind == type_kind::ARRAY || ( one.kind == type_kind::RECORD && initialize_constructors ( t, element ) < 0 );
	int64_t count = 0;
	bool open = false;
	bool alike = t.tokens [ t.at + 1 ].kind == token_kind::NAME;

	if ( t.tokens [ t.at + 1 ].kind == token_kind::STRING && initialize_is_text ( t, types_array ( t.types, element, 1 ), 0 ) )
		return initialize_text_length ( t, t.at + 1 );

	for ( int32_t at = t.at + 1; at < close; ) {

		int32_t end = read_element_end ( t, at, false );
		bool expands = end > at + 1 && piece_mark ( t.tokens [ end - 1 ], "..." );
		pack_expansion packs;

		open = open || !piece_mark ( t.tokens [ at ], "{" );
		alike = alike && !expands && t.tokens [ at ].name == t.tokens [ t.at + 1 ].name;
		count += expands && templates_expansion ( t, at, end - 1, end - 1, packs ) && !packs.placeholder ? packs.length : 1;
		at = end + 1;

	}

	return holds && open && !t.pattern ? aggregates_length ( t, element, alike ? count : -1 ) : count;

}