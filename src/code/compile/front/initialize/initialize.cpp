#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/literals/literals.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/declarations/special/special.h"
#include "code/compile/front/expressions/access/access.h"
#include "code/compile/front/expressions/packs/packs.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/bases/bases.h"
#include "stock/memory/bytes/bytes.h"

code::init_place code::initialize_at ( const init_place& base, int64_t offset ) {

	init_place made = base;

	made.offset += offset;

	return made;

}

int32_t code::initialize_address ( translation& t, const init_place& at ) {

	return lower_offset ( t, at.address, at.offset );

}

void code::initialize_zero ( translation& t, const init_place& at, int64_t size ) {

	if ( at.symbol >= 0 || size <= 0 )
		return;

	lower_zero ( t, initialize_address ( t, at ), size );

}

bool code::initialize_is_text ( translation& t, int32_t array, int32_t given ) {

	const type_entry& one = types_at ( t.types, array );

	if ( one.kind != type_kind::ARRAY )
		return false;

	type_kind element = types_kind ( t.types, types_unqualified ( t.types, one.base ) );
	bool character = element == type_kind::CHAR || element == type_kind::SCHAR || element == type_kind::UCHAR || element == type_kind::CHAR8 || element == type_kind::WCHAR || element == type_kind::CHAR16 || element == type_kind::CHAR32;

	if ( !character )
		return false;

	if ( given == 0 )
		return true;

	const type_entry& source = types_at ( t.types, types_unqualified ( t.types, given ) );

	return source.kind == type_kind::ARRAY && types_builtin_size ( types_kind ( t.types, types_unqualified ( t.types, source.base ) ) ) == types_builtin_size ( element );

}

void code::initialize_vfptr ( translation& t, const init_place& at, int32_t type, bool complete ) {

	const type_entry& one = types_at ( t.types, type );

	if ( one.kind != type_kind::RECORD || one.entity < 0 || ( t.records [ one.entity ].vfptr == ENTITIES_NO_VFPTR && t.records [ one.entity ].table_offsets.empty ( ) ) )
		return;

	if ( at.symbol < 0 ) {

		calls_store_vfptr ( t, initialize_address ( t, at ), type );

		return;

	}

	int32_t record_index = one.entity;

	if ( t.records [ record_index ].vfptr != ENTITIES_NO_VFPTR )
		initialize_relocate ( t, at.symbol, at.offset + t.records [ record_index ].vfptr, calls_vtable ( t, record_index ) );

	for ( int32_t k = 0; k < t.records [ record_index ].table_offsets.count ( ); k++ )
		if ( complete || t.records [ record_index ].table_vbases [ k ] < 0 )
			initialize_relocate ( t, at.symbol, at.offset + t.records [ record_index ].table_offsets [ k ], dynamic_secondary_vtable ( t, record_index, k ) );

}

void code::initialize_virtual_bases ( translation& t, const init_place& at, int32_t record_index, int32_t place ) {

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

	for ( int32_t i = 0; i < vbases.count ( ); i++ )
		initialize_part ( t, initialize_at ( at, offsets [ i ] ), t.records [ vbases [ i ] ].type, place );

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
		initialize_construct ( t, initialize_address ( t, at ), type, none, false, place );

		return;

	}

	initialize_bases ( t, at, one.entity, place );
	initialize_vfptr ( t, at, type, false );
	initialize_fields ( t, at, one.entity, 0, false, place );

}

void code::initialize_relocate ( translation& t, int32_t symbol, int64_t offset, int32_t target ) {

	ir_relocation moved;

	moved.offset = offset;
	moved.symbol = target;

	for ( int32_t i = t.module.symbols [ symbol ].relocations.count ( ) - 1; i >= 0; i-- )
		if ( t.module.symbols [ symbol ].relocations [ i ].offset == moved.offset )
			t.module.symbols [ symbol ].relocations.remove ( i );

	t.module.symbols [ symbol ].relocations.push ( moved );

}

int32_t code::initialize_constructors ( translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, types_unqualified ( t.types, type ) );

	if ( one.kind != type_kind::RECORD || one.entity < 0 || !t.records [ one.entity ].user_constructor )
		return -1;

	return scopes_find_here ( t, t.records [ one.entity ].members, names_intern ( t.names, DECLARATIONS_CONSTRUCTOR ) );

}

bool code::initialize_braced_arguments ( translation& t, stock::list < operand >& out ) {

	bool angle = t.in_angle;

	t.in_angle = false;
	t.at++;

	while ( !read_end ( t ) && !read_mark ( t, "}" ) ) {

		if ( read_mark ( t, "{" ) ) {

			operand braced;

			braced.kind = operand_kind::BRACED;
			braced.type = types_builtin ( type_kind::VOID );
			braced.number = t.at;
			braced.place = t.at;
			read_skip_balanced ( t );
			out.push ( braced );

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

	const type_entry& one = types_at ( t.types, types_unqualified ( t.types, type ) );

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

	const stock::list < int32_t > vbases = t.records [ record_index ].vbases;
	const stock::list < int64_t > offsets = t.records [ record_index ].vbase_offsets;

	if ( vbases.empty ( ) || !lower_live ( t ) )
		return;

	bases_store_vbptrs ( t, to, record_index );

	for ( int32_t i = 0; i < vbases.count ( ); i++ ) {

		operand part = source;

		part.type = t.records [ vbases [ i ] ].type;
		part.value = bases_vbase_address ( t, source.value, record_index, vbases [ i ] );
		part.lvalue = true;
		initialize_copy_part ( t, lower_offset ( t, to, offsets [ i ] ), part, part.type, place );

	}

}

void code::initialize_copy_as ( translation& t, int32_t to, const operand& from, int32_t type, bool part, int32_t place ) {

	int32_t plain = types_unqualified ( t.types, type );
	const type_entry one = types_at ( t.types, plain );
	operand source = convert_address ( t, from );
	bool virtual_bases = one.kind == type_kind::RECORD && one.entity >= 0 && !t.records [ one.entity ].vbases.empty ( );

	if ( expressions_is_bad ( source ) || to < 0 )
		return;

	if ( !( part && virtual_bases ) && !from.lvalue && cleanup_release ( t, source.value ) ) {

		lower_copy ( t, to, source.value, scopes_size ( t, plain ) );

		return;

	}

	if ( !initialize_copy_nontrivial ( t, plain ) ) {

		lower_copy ( t, to, source.value, scopes_size ( t, plain ) );

		return;

	}

	if ( one.kind == type_kind::ARRAY ) {

		int64_t size = scopes_size ( t, one.base );

		for ( int64_t i = 0; i < one.length; i++ ) {

			operand element = source;

			element.type = one.base;
			element.value = lower_offset ( t, source.value, i * size );
			initialize_copy ( t, lower_offset ( t, to, i * size ), element, one.base, place );

		}

		return;

	}

	int32_t record_index = one.entity;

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

		if ( t.functions [ chosen ].flags & FUNCTION_DEFAULTED ) {

			if ( !part )
				initialize_copy_vbases ( t, to, source, record_index, place );

			initialize_copy_fields ( t, to, source, record_index, place );
			calls_store_vfptr ( t, to, plain );

			return;

		}

		t.part_next = part;
		calls_function ( t, chosen, to, plain, arguments, place );

		return;

	}

	if ( !part )
		initialize_copy_vbases ( t, to, source, record_index, place );

	initialize_copy_fields ( t, to, source, record_index, place );
	calls_store_vfptr ( t, to, plain );

}

void code::initialize_parts ( translation& t, int32_t record_index, stock::list < int64_t >& offsets, stock::list < int32_t >& types ) {

	offsets.clear ( );
	types.clear ( );

	for ( int32_t i = 0; i < t.records [ record_index ].bases.count ( ); i++ ) {

		if ( t.records [ record_index ].base_virtual [ i ] || scopes_empty ( t, t.records [ record_index ].bases [ i ] ) )
			continue;

		offsets.push ( t.records [ record_index ].base_offsets [ i ] );
		types.push ( t.records [ t.records [ record_index ].bases [ i ] ].type );

	}

	for ( int32_t index : t.records [ record_index ].fields ) {

		offsets.push ( t.fields [ index ].offset );
		types.push ( t.fields [ index ].type );

	}

}

void code::initialize_bases ( translation& t, const init_place& at, int32_t record_index, int32_t place ) {

	for ( int32_t i = 0; i < t.records [ record_index ].bases.count ( ); i++ ) {

		int32_t base = t.records [ record_index ].bases [ i ];

		if ( !t.records [ record_index ].base_virtual [ i ] && initialize_needs_code ( t, t.records [ base ].type ) )
			initialize_part ( t, initialize_at ( at, t.records [ record_index ].base_offsets [ i ] ), t.records [ base ].type, place );

	}

}

void code::initialize_copy_fields ( translation& t, int32_t to, const operand& source, int32_t record_index, int32_t place ) {

	stock::list < int64_t > offsets;
	stock::list < int32_t > types;
	int64_t done = 0;
	int64_t size = t.records [ record_index ].size;
	bool gaps = t.records [ record_index ].vbases.empty ( );
	int32_t parts = 0;

	initialize_parts ( t, record_index, offsets, types );

	for ( int32_t i = 0; i < t.records [ record_index ].bases.count ( ); i++ )
		if ( !t.records [ record_index ].base_virtual [ i ] && !scopes_empty ( t, t.records [ record_index ].bases [ i ] ) )
			parts++;

	for ( int32_t i = 0; i < offsets.count ( ); i++ ) {

		if ( gaps && !initialize_copy_nontrivial ( t, types [ i ] ) )
			continue;

		if ( gaps && offsets [ i ] > done )
			lower_copy ( t, lower_offset ( t, to, done ), lower_offset ( t, source.value, done ), offsets [ i ] - done );

		operand part = source;

		part.type = types [ i ];
		part.value = lower_offset ( t, source.value, offsets [ i ] );

		if ( i < parts )
			initialize_copy_part ( t, lower_offset ( t, to, offsets [ i ] ), part, types [ i ], place );
		else
			initialize_copy ( t, lower_offset ( t, to, offsets [ i ] ), part, types [ i ], place );

		done = offsets [ i ] + ( i < parts ? t.records [ types_at ( t.types, types [ i ] ).entity ].nv_size : scopes_size ( t, types [ i ] ) );

	}

	if ( gaps && size > done )
		lower_copy ( t, lower_offset ( t, to, done ), lower_offset ( t, source.value, done ), size - done );

}

bool code::initialize_assign_nontrivial ( translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, types_unqualified ( t.types, type ) );

	if ( one.kind == type_kind::ARRAY )
		return initialize_assign_nontrivial ( t, one.base );

	if ( one.kind != type_kind::RECORD || one.entity < 0 )
		return false;

	int32_t record_index = one.entity;

	if ( scopes_head ( t, t.records [ record_index ].members, names_intern ( t.names, "operator=" ) ) >= 0 || t.records [ record_index ].vfptr != ENTITIES_NO_VFPTR || !t.records [ record_index ].vbases.empty ( ) )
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

		lower_copy ( t, target.value, source.value, scopes_size ( t, plain ) );

		return;

	}

	if ( one.kind == type_kind::ARRAY ) {

		int64_t size = scopes_size ( t, one.base );

		for ( int64_t i = 0; i < one.length; i++ ) {

			operand left = target;
			operand right = source;

			left.type = one.base;
			left.value = lower_offset ( t, target.value, i * size );
			right.type = one.base;
			right.value = lower_offset ( t, source.value, i * size );
			initialize_assign ( t, left, right, one.base, place );

		}

		return;

	}

	if ( scopes_head ( t, t.records [ one.entity ].members, names_intern ( t.names, "operator=" ) ) >= 0 ) {

		operand pair [ 2 ] = { target, source };
		bool found = false;

		pair [ 0 ].lvalue = true;
		expressions_overloaded ( t, mark_of ( "=" ), pair, 2, place, found );

		return;

	}

	stock::list < int64_t > offsets;
	stock::list < int32_t > types;
	int64_t done = t.records [ one.entity ].vfptr != ENTITIES_NO_VFPTR ? 8 : 0;
	int64_t size = t.records [ one.entity ].size;
	const stock::list < int32_t > vbases = t.records [ one.entity ].vbases;
	bool gaps = vbases.empty ( );

	for ( int32_t i = 0; i < vbases.count ( ) && lower_live ( t ); i++ ) {

		operand left = target;
		operand right = source;

		left.type = t.records [ vbases [ i ] ].type;
		left.value = bases_vbase_address ( t, target.value, one.entity, vbases [ i ] );
		right.type = left.type;
		right.value = bases_vbase_address ( t, source.value, one.entity, vbases [ i ] );
		initialize_assign ( t, left, right, left.type, place );

	}

	initialize_parts ( t, one.entity, offsets, types );

	for ( int32_t i = 0; i < offsets.count ( ); i++ ) {

		if ( gaps && ( !initialize_assign_nontrivial ( t, types [ i ] ) || offsets [ i ] + scopes_size ( t, types [ i ] ) <= done ) )
			continue;

		if ( gaps && offsets [ i ] > done )
			lower_copy ( t, lower_offset ( t, target.value, done ), lower_offset ( t, source.value, done ), offsets [ i ] - done );

		operand left = target;
		operand right = source;

		left.type = types [ i ];
		left.value = lower_offset ( t, target.value, offsets [ i ] );
		right.type = types [ i ];
		right.value = lower_offset ( t, source.value, offsets [ i ] );
		initialize_assign ( t, left, right, types [ i ], place );
		done = offsets [ i ] + scopes_size ( t, types [ i ] );

	}

	if ( gaps && size > done )
		lower_copy ( t, lower_offset ( t, target.value, done ), lower_offset ( t, source.value, done ), size - done );

}

bool code::initialize_construct ( translation& t, int32_t address, int32_t type, stock::list < operand >& arguments, bool copying, int32_t place ) {

	int32_t plain = types_unqualified ( t.types, type );
	int32_t record_index = types_at ( t.types, plain ).entity;
	int32_t found = initialize_constructors ( t, plain );
	bool part = t.part_next;
	int32_t flag = t.flag_next;
	init_place at;

	at.address = address;
	t.part_next = false;
	t.flag_next = -1;

	for ( const operand& one : arguments )
		if ( expressions_is_bad ( one ) )
			return false;

	if ( arguments.count ( ) == 1 && arguments [ 0 ].kind != operand_kind::BRACED && convert_same_unqualified ( t, arguments [ 0 ].type, plain ) ) {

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

	if ( t.functions [ chosen ].flags & FUNCTION_DEFAULTED ) {

		if ( arguments.empty ( ) ) {

			if ( !part )
				initialize_virtual_bases ( t, at, record_index, place );

			initialize_bases ( t, at, record_index, place );
			calls_store_vfptr ( t, address, plain );
			initialize_fields ( t, at, record_index, 0, false, place );

		} else if ( !t.records [ record_index ].vbases.empty ( ) ) {

			initialize_copy_as ( t, address, arguments [ 0 ], plain, part, place );

		} else {

			operand source = convert_address ( t, arguments [ 0 ] );

			lower_copy ( t, address, source.value, scopes_size ( t, plain ) );
			calls_store_vfptr ( t, address, plain );

		}

		return true;

	}

	t.part_next = part;
	t.flag_next = flag;
	calls_function ( t, chosen, address, plain, arguments, place );

	return true;

}

bool code::initialize_needs_code ( translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	if ( one.kind == type_kind::ARRAY )
		return initialize_needs_code ( t, one.base );

	if ( one.kind != type_kind::RECORD )
		return false;

	const record& made = t.records [ one.entity ];

	if ( made.user_constructor || made.vfptr != ENTITIES_NO_VFPTR || !made.vbases.empty ( ) )
		return true;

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
	init_place inner = initialize_at ( at, one.offset );
	stock::list < pack_index > packs;
	int32_t saved_at = 0;
	int32_t current = 0;
	bool pattern = false;
	bool angle = false;
	int32_t split = -1;
	bool discard = false;
	int32_t this_value = -1;
	int32_t this_type = 0;

	templates_save ( t, packs, saved_at, current, pattern, angle, split, discard );
	t.discard = discard;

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

	if ( read_mark ( t, "{" ) ) {

		initialize_list ( t, inner, one.type, true, place );

	} else {

		operand value = expressions_assignment ( t );

		if ( !expressions_is_bad ( value ) )
			initialize_from ( t, inner, one.type, value, one.place );

	}

	if ( t.emit >= 0 ) {

		t.emissions [ t.emit ].this_value = this_value;
		t.emissions [ t.emit ].this_type = this_type;

	}

	templates_restore ( t, packs, saved_at, current, pattern, angle, split, discard );

}

void code::initialize_fields ( translation& t, const init_place& at, int32_t record_index, int32_t first_field, bool zeroed, int32_t place ) {

	initialize_fields_between ( t, at, record_index, first_field, t.records [ record_index ].fields.count ( ), zeroed, place );

}

void code::initialize_fields_between ( translation& t, const init_place& at, int32_t record_index, int32_t first_field, int32_t end_field, bool zeroed, int32_t place ) {

	stock::list < int32_t > fields = t.records [ record_index ].fields;

	if ( t.records [ record_index ].is_union && first_field > 0 )
		return;

	for ( int32_t i = first_field; i < end_field && i < fields.count ( ); i++ ) {

		const field one = t.fields [ fields [ i ] ];

		if ( one.init_first >= 0 ) {

			initialize_member ( t, at, record_index, fields [ i ], place );

		} else if ( zeroed ) {

			initialize_zero ( t, initialize_at ( at, one.offset ), scopes_size ( t, one.type ) );

			if ( initialize_needs_code ( t, one.type ) )
				initialize_default ( t, initialize_at ( at, one.offset ), one.type, place );

		} else if ( initialize_needs_code ( t, one.type ) ) {

			initialize_default ( t, initialize_at ( at, one.offset ), one.type, place );

		}

		if ( t.records [ record_index ].is_union )
			return;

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

		initialize_construct ( t, initialize_address ( t, at ), type, none, false, place );

		return;

	}

	if ( one.kind == type_kind::RECORD ) {

		initialize_virtual_bases ( t, at, one.entity, place );
		initialize_bases ( t, at, one.entity, place );
		initialize_vfptr ( t, at, type, true );
		initialize_fields ( t, at, one.entity, 0, false, place );

		return;

	}

	if ( one.kind != type_kind::ARRAY )
		return;

	int64_t size = scopes_size ( t, one.base );

	if ( at.symbol >= 0 || one.length <= INITIALIZE_LOOP_ELEMENTS || !lower_live ( t ) ) {

		for ( int64_t i = 0; i < one.length; i++ )
			initialize_default ( t, initialize_at ( at, i * size ), one.base, place );

		return;

	}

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

	element.address = lower_add ( t, ir_op::ADD, ir_type::I64, initialize_address ( t, at ), lower_add ( t, ir_op::MUL, ir_type::I64, lower_load ( t, ir_type::I64, counter ), lower_constant ( t, ir_type::I64, size ) ) );
	initialize_default ( t, element, one.base, place );
	lower_store ( t, counter, lower_add ( t, ir_op::ADD, ir_type::I64, lower_load ( t, ir_type::I64, counter ), lower_constant ( t, ir_type::I64, 1 ) ) );
	lower_jump ( t, head );
	lower_enter ( t, done );

}

void code::initialize_value ( translation& t, const init_place& at, int32_t type, int32_t place ) {

	initialize_zero ( t, at, scopes_size ( t, type ) );
	initialize_default ( t, at, type, place );

}

bool code::initialize_constant ( translation& t, const init_place& at, int32_t type, const operand& given, int32_t place ) {

	ir_symbol& data = t.module.symbols [ at.symbol ];
	int32_t plain = types_unqualified ( t.types, type );
	const type_entry one = types_at ( t.types, plain );
	int64_t size = scopes_size ( t, plain );

	if ( at.offset < 0 || size < 0 || at.offset + size > data.bytes.count ( ) )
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

	if ( value.global >= 0 ) {

		ir_relocation moved;

		moved.offset = at.offset;
		moved.symbol = value.global;
		moved.addend = value.number;
		t.module.symbols [ at.symbol ].relocations.push ( moved );
		stock::bytes_zero ( bytes, 8 );

		return true;

	}

	if ( types_is_floating ( t.types, plain ) ) {

		if ( size == 4 ) {

			float real = static_cast < float > ( value.real );

			stock::bytes_copy ( bytes, &real, 4 );

		} else {

			double real = value.real;

			stock::bytes_copy ( bytes, &real, 8 );

		}

		return true;

	}

	int64_t number = value.number;

	stock::bytes_copy ( bytes, &number, size );

	return true;

}

void code::initialize_from ( translation& t, const init_place& at, int32_t type, const operand& value, int32_t place ) {

	if ( expressions_is_bad ( value ) )
		return;

	if ( at.symbol >= 0 ) {

		initialize_constant ( t, at, type, value, place );

		return;

	}

	const type_entry one = types_at ( t.types, types_unqualified ( t.types, type ) );
	int64_t slice = 0;

	if ( one.kind == type_kind::RECORD && value.kind == operand_kind::ADDRESS && convert_base_offset ( t, value.type, type, false, slice ) ) {

		operand part = value;

		part.value = convert_base_address ( t, value.value, value.type, type );
		part.type = types_unqualified ( t.types, type );
		part.lvalue = true;
		initialize_copy ( t, initialize_address ( t, at ), part, type, place );

		return;

	}

	if ( one.kind == type_kind::RECORD && ( value.kind == operand_kind::ADDRESS || value.kind == operand_kind::VALUE ) && convert_same_unqualified ( t, value.type, type ) ) {

		initialize_copy ( t, initialize_address ( t, at ), value, type, place );

		return;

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

	expressions_store ( t, initialize_address ( t, at ), type, value, place );

}

bool code::initialize_list ( translation& t, const init_place& at, int32_t type, bool braced, int32_t place ) {

	const type_entry one = types_at ( t.types, types_unqualified ( t.types, type ) );
	bool angle = t.in_angle;

	if ( one.kind == type_kind::RECORD && t.records [ one.entity ].user_constructor ) {

		stock::list < operand > arguments;

		if ( braced ) {

			if ( !initialize_braced_arguments ( t, arguments ) )
				return false;

		} else {

			arguments.push ( expressions_assignment ( t ) );

		}

		if ( at.symbol >= 0 ) {

			read_problem ( t, place, "a global of a class with a constructor would need code when the module loads; build it inside a function instead" );

			return false;

		}

		return initialize_construct ( t, initialize_address ( t, at ), type, arguments, false, place );

	}

	if ( !read_enter ( t ) ) {

		read_leave ( t );

		return false;

	}

	t.in_angle = false;

	if ( braced )
		t.at++;

	if ( one.kind != type_kind::ARRAY && one.kind != type_kind::RECORD ) {

		if ( braced && read_take_mark ( t, "}" ) ) {

			initialize_from ( t, at, type, types_is_floating ( t.types, type ) ? convert_real ( types_unqualified ( t.types, type ), 0.0 ) : convert_constant ( types_builtin ( type_kind::INT ), 0 ), place );
			t.in_angle = angle;
			read_leave ( t );

			return true;

		}

		operand value = braced && read_mark ( t, "{" ) ? expressions_bad ( ) : expressions_assignment ( t );

		if ( braced && read_mark ( t, "{" ) )
			read_problem ( t, t.at, "too many braces around a single value" );

		initialize_from ( t, at, type, value, place );

		if ( braced ) {

			read_take_mark ( t, "," );
			read_expect ( t, "}" );

		}

		t.in_angle = angle;
		read_leave ( t );

		return true;

	}

	if ( one.kind == type_kind::ARRAY && braced && read_peek ( t ).kind == token_kind::STRING && initialize_is_text ( t, types_unqualified ( t.types, type ), 0 ) ) {

		operand value = expressions_assignment ( t );

		initialize_from ( t, at, type, value, place );
		read_take_mark ( t, "," );
		read_expect ( t, "}" );
		t.in_angle = angle;
		read_leave ( t );

		return true;

	}

	int32_t count = 0;
	bool fine = true;

	if ( one.kind == type_kind::ARRAY ) {

		int64_t size = scopes_size ( t, one.base );

		while ( !read_end ( t ) && !( braced && read_mark ( t, "}" ) ) && ( braced || count < one.length ) ) {

			if ( count >= one.length ) {

				read_problem ( t, t.at, "too many initializers for this array" );
				read_skip_to ( t, "}" );
				fine = false;

				break;

			}

			int32_t start = t.at;
			int32_t end = read_element_end ( t, start, false );

			if ( end > start && piece_mark ( t.tokens [ end - 1 ], "..." ) ) {

				int32_t pack = -1;
				int32_t length = 0;

				if ( !templates_expansion ( t, start, end, pack, length ) ) {

					read_problem ( t, start, "... must follow a pattern that names a parameter pack" );
					fine = false;

					break;

				}

				for ( int32_t k = 0; k < length && count < one.length; k++ ) {

					pack_index index;

					index.symbol = pack;
					index.index = k;
					t.packs.push ( index );
					t.at = start;
					initialize_from ( t, initialize_at ( at, count * size ), one.base, expressions_assignment ( t ), place );
					t.packs.pop ( );
					count++;

				}

				if ( length > 0 && count >= one.length && length > one.length ) {

					read_problem ( t, start, "too many initializers for this array" );
					fine = false;

				}

				t.at = end;

				if ( !read_mark ( t, "," ) )
					break;

				t.at++;

				continue;

			}

			init_place element = initialize_at ( at, count * size );
			const type_entry inner = types_at ( t.types, one.base );

			if ( read_mark ( t, "{" ) )
				initialize_list ( t, element, one.base, true, place );
			else if ( inner.kind == type_kind::ARRAY || inner.kind == type_kind::RECORD )
				initialize_list ( t, element, one.base, false, place );
			else
				initialize_from ( t, element, one.base, expressions_assignment ( t ), place );

			count++;

			if ( read_failed ( t ) ) {

				fine = false;

				break;

			}

			if ( !read_mark ( t, "," ) )
				break;

			if ( !braced && ( count >= one.length || read_mark ( t, "}", 1 ) ) )
				break;

			t.at++;

		}

		if ( count < one.length ) {

			initialize_zero ( t, initialize_at ( at, count * size ), ( one.length - count ) * size );

			if ( initialize_needs_code ( t, one.base ) )
				for ( int64_t i = count; i < one.length; i++ )
					initialize_default ( t, initialize_at ( at, i * size ), one.base, place );

		}

	} else {

		const record& made = t.records [ one.entity ];
		stock::list < int32_t > fields = made.fields;
		int32_t limit = made.is_union ? 1 : fields.count ( );

		if ( !made.bases.empty ( ) ) {

			if ( !( braced && read_mark ( t, "}" ) ) ) {

				read_problem ( t, t.at, "braces with values for a class with base classes are not supported yet; give it a constructor" );
				t.in_angle = angle;
				read_leave ( t );

				return false;

			}

			if ( !made.vbases.empty ( ) )
				initialize_zero ( t, at, made.size );

			for ( int32_t i = 0; i < made.bases.count ( ) && made.vbases.empty ( ); i++ )
				initialize_zero ( t, initialize_at ( at, made.base_offsets [ i ] ), t.records [ made.bases [ i ] ].nv_size );

			initialize_virtual_bases ( t, at, one.entity, place );
			initialize_bases ( t, at, one.entity, place );

		}

		initialize_vfptr ( t, at, t.records [ one.entity ].type, true );

		while ( !read_end ( t ) && !( braced && read_mark ( t, "}" ) ) && ( braced || count < limit ) ) {

			if ( count >= limit && !( braced && read_mark ( t, "." ) && read_peek ( t, 1 ).kind == token_kind::NAME ) ) {

				read_problem ( t, t.at, "too many initializers for this class" );
				read_skip_to ( t, "}" );
				fine = false;

				break;

			}

			if ( braced && read_mark ( t, "." ) && read_peek ( t, 1 ).kind == token_kind::NAME ) {

				int32_t name = read_peek ( t, 1 ).name;
				int32_t chosen = -1;

				for ( int32_t f = 0; f < fields.count ( ) && chosen < 0; f++ )
					if ( t.fields [ fields [ f ] ].name == name )
						chosen = f;

				if ( chosen < 0 || chosen < count ) {

					stock::writer message;

					if ( chosen < 0 ) {

						scopes_write_type ( t, t.records [ one.entity ].type, message );
						message.add ( " has no member named " ).add ( names_letters ( t.names, name ) );

					} else {

						message.add ( "designators must name members in the order they are declared; " ).add ( names_letters ( t.names, name ) ).add ( " comes before a member already set" );

					}

					read_problem ( t, t.at + 1, message );
					read_skip_to ( t, "}" );
					fine = false;

					break;

				}

				if ( !t.records [ one.entity ].is_union && chosen > count )
					initialize_fields_between ( t, at, one.entity, count, chosen, true, place );

				count = chosen;
				t.at += 2;
				read_take_mark ( t, "=" );

			}

			const field member = t.fields [ fields [ count ] ];
			init_place inner_place = initialize_at ( at, member.offset );
			const type_entry inner = types_at ( t.types, member.type );

			if ( read_mark ( t, "{" ) )
				initialize_list ( t, inner_place, member.type, true, place );
			else if ( inner.kind == type_kind::ARRAY || inner.kind == type_kind::RECORD ) {

				int32_t start = t.at;
				operand value = expressions_assignment ( t );

				if ( !expressions_is_bad ( value ) && convert_same_unqualified ( t, value.type, member.type ) ) {

					initialize_from ( t, inner_place, member.type, value, place );

				} else {

					t.at = start;
					initialize_list ( t, inner_place, member.type, false, place );

				}

			} else
				initialize_from ( t, inner_place, member.type, expressions_assignment ( t ), place );

			count++;

			if ( read_failed ( t ) ) {

				fine = false;

				break;

			}

			if ( !read_mark ( t, "," ) )
				break;

			if ( !braced && ( count >= limit || read_mark ( t, "}", 1 ) ) )
				break;

			t.at++;

		}

		if ( count < limit )
			initialize_fields ( t, at, one.entity, count, true, place );

	}

	if ( braced ) {

		read_take_mark ( t, "," );

		if ( !read_expect ( t, "}" ) )
			fine = false;

	}

	t.in_angle = angle;
	read_leave ( t );

	return fine;

}

void code::initialize_braced ( translation& t, const init_place& at, int32_t type, int32_t place ) {

	initialize_list ( t, at, type, true, place );

}

void code::initialize_local ( translation& t, int32_t address, int32_t type, int32_t place ) {

	init_place at;

	at.address = address;

	if ( initialize_constructors ( t, type ) >= 0 ) {

		stock::list < operand > arguments;
		bool copying = read_take_mark ( t, "=" );

		if ( copying && !read_mark ( t, "{" ) ) {

			initialize_from ( t, at, type, expressions_assignment ( t ), place );

			return;

		}

		if ( read_mark ( t, "{" ) ) {

			if ( !initialize_braced_arguments ( t, arguments ) )
				return;

		} else if ( read_mark ( t, "(" ) ) {

			if ( !expressions_arguments ( t, arguments ) )
				return;

		}

		initialize_construct ( t, address, type, arguments, copying, place );

		return;

	}

	if ( read_take_mark ( t, "=" ) ) {

		if ( read_mark ( t, "{" ) )
			initialize_list ( t, at, type, true, place );
		else
			initialize_from ( t, at, type, expressions_assignment ( t ), place );

		return;

	}

	if ( read_mark ( t, "{" ) ) {

		initialize_list ( t, at, type, true, place );

		return;

	}

	if ( read_mark ( t, "(" ) ) {

		stock::list < operand > arguments;

		if ( !expressions_arguments ( t, arguments ) )
			return;

		if ( arguments.count ( ) != 1 ) {

			read_problem ( t, place, "a type that is not a class with constructors takes one value in ( ); use { } for more" );

			return;

		}

		if ( arguments [ 0 ].kind == operand_kind::BRACED ) {

			int32_t back = t.at;

			t.at = static_cast < int32_t > ( arguments [ 0 ].number );
			initialize_list ( t, at, type, true, place );
			t.at = back;

			return;

		}

		initialize_from ( t, at, type, arguments [ 0 ], place );

		return;

	}

	initialize_default ( t, at, type, place );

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
	int32_t emit = t.emit;

	at.symbol = symbol;
	t.discard = true;
	t.emit = -1;

	if ( read_take_mark ( t, "=" ) ) {

		if ( read_mark ( t, "{" ) )
			initialize_list ( t, at, type, true, place );
		else
			initialize_from ( t, at, type, expressions_assignment ( t ), place );

	} else if ( read_mark ( t, "{" ) ) {

		initialize_list ( t, at, type, true, place );

	} else {

		initialize_default ( t, at, type, place );

	}

	t.discard = discard;
	t.emit = emit;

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

int64_t code::initialize_unsized_length ( translation& t ) {

	int64_t length = -1;

	if ( read_mark ( t, "=" ) && read_mark ( t, "{", 1 ) ) {

		t.at++;
		length = initialize_count ( t );
		t.at--;

	} else if ( read_mark ( t, "{" ) ) {

		length = initialize_count ( t );

	} else if ( read_mark ( t, "=" ) && read_peek ( t, 1 ).kind == token_kind::STRING ) {

		literal_encoding encoding = literal_encoding::PLAIN;

		for ( int32_t k = t.at + 1; k < t.token_count && t.tokens [ k ].kind == token_kind::STRING; k++ )
			if ( encoding == literal_encoding::PLAIN )
				encoding = literals_encoding_of ( t.tokens [ k ].letters, t.tokens [ k ].size );

		length = 1;

		for ( int32_t k = t.at + 1; k < t.token_count && t.tokens [ k ].kind == token_kind::STRING; k++ )
			length += literals_units ( t.tokens [ k ].letters, t.tokens [ k ].size, encoding );

	}

	return length;

}

int64_t code::initialize_count ( translation& t ) {

	int32_t close = read_close_of ( t, t.at );
	int64_t count = 0;
	bool any = false;

	for ( int32_t at = t.at + 1; at < close; at++ ) {

		const piece& one = t.tokens [ at ];

		if ( piece_mark ( one, "(" ) || piece_mark ( one, "[" ) || piece_mark ( one, "{" ) ) {

			any = true;
			at = read_close_of ( t, at );

			continue;

		}

		if ( piece_mark ( one, "," ) ) {

			count++;
			any = false;

			continue;

		}

		any = true;

	}

	return count + ( any ? 1 : 0 );

}