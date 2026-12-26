#include "code/compile/front/plain_c/rules/rules.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/globals/globals.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

int32_t code::c_tag ( translation& t, int32_t name ) {

	if ( t.c_year == 0 || name < 0 )
		return name;

	stock::text tag = stock::writer ( ).letter ( ' ' ).add ( names_letters ( t.names, name ) ).take ( );

	return names_intern ( t.names, tag.get ( ), tag.size ( ) );

}

int32_t code::c_tag_home ( const translation& t ) {

	int32_t scope = t.current;

	while ( t.c_year > 0 && t.scopes [ scope ].kind == scope_kind::RECORD )
		scope = t.scopes [ scope ].parent;

	return scope;

}

bool code::c_open_parameters ( const translation& t, int32_t function_type ) {

	const type_entry& one = types_at ( t.types, function_type );

	return t.c_year > 0 && one.count == 0 && one.variadic;

}

bool code::c_records_agree ( translation& t, int32_t one, int32_t other ) {

	const record& a = t.records [ one ];
	const record& b = t.records [ other ];

	if ( a.is_union != b.is_union || a.fields.count ( ) != b.fields.count ( ) || a.size != b.size )
		return false;

	for ( int32_t i = 0; i < a.fields.count ( ); i++ ) {

		const field& x = t.fields [ a.fields [ i ] ];
		const field& y = t.fields [ b.fields [ i ] ];
		const type_entry held = types_at ( t.types, types_unqualified ( t.types, x.type ) );
		const type_entry given = types_at ( t.types, types_unqualified ( t.types, y.type ) );
		bool same = x.type == y.type;

		if ( !same && held.kind == given.kind && types_is_const ( t.types, x.type ) == types_is_const ( t.types, y.type ) ) {

			if ( held.kind == type_kind::RECORD )
				same = t.records [ held.entity ].name == t.records [ given.entity ].name && c_records_agree ( t, held.entity, given.entity );
			else if ( held.kind == type_kind::ENUM )
				same = t.enums [ held.entity ].name == t.enums [ given.entity ].name && c_enums_agree ( t, held.entity, given.entity );

		}

		if ( !same || x.name != y.name || x.offset != y.offset || x.is_bits != y.is_bits || x.bits.count != y.bits.count || x.bits.first != y.bits.first )
			return false;

	}

	return true;

}

bool code::c_enums_agree ( translation& t, int32_t one, int32_t other ) {

	const enumeration& a = t.enums [ one ];
	const enumeration& b = t.enums [ other ];

	if ( a.underlying != b.underlying || a.values.count ( ) != b.values.count ( ) )
		return false;

	for ( int32_t i = 0; i < a.values.count ( ); i++ )
		if ( t.symbols [ a.values [ i ] ].name != t.symbols [ b.values [ i ] ].name || t.symbols [ a.values [ i ] ].value != t.symbols [ b.values [ i ] ].value )
			return false;

	return true;

}

bool code::c_pointers_mix ( translation& t, int32_t from, int32_t to, int32_t place ) {

	int32_t held = types_at ( t.types, from ).base;
	int32_t wanted = types_at ( t.types, to ).base;
	bool agree = convert_as_c_does ( t, held, wanted );
	bool drops = types_is_const ( t.types, held ) && !types_is_const ( t.types, wanted );
	stock::writer message;

	if ( !agree && ( types_kind ( t.types, held ) == type_kind::FUNCTION || types_kind ( t.types, wanted ) == type_kind::FUNCTION ) )
		return false;

	if ( agree && !drops )
		return true;

	scopes_write_type ( t, from, message );
	message.add ( agree ? " loses its const when it becomes " : " becomes a pointer to another type without a cast: " );
	scopes_write_type ( t, to, message );
	read_warning ( t, place, message );

	return true;

}

bool code::c_types_agree ( translation& t, int32_t one, int32_t other ) {

	if ( one == other )
		return true;

	const type_entry a = types_at ( t.types, types_unqualified ( t.types, one ) );
	const type_entry b = types_at ( t.types, types_unqualified ( t.types, other ) );

	if ( types_qualifiers ( t.types, one ) != types_qualifiers ( t.types, other ) )
		return false;

	if ( ( a.kind == type_kind::ENUM ) != ( b.kind == type_kind::ENUM ) )
		return a.kind == type_kind::ENUM ? t.enums [ a.entity ].underlying == types_unqualified ( t.types, other ) : t.enums [ b.entity ].underlying == types_unqualified ( t.types, one );

	if ( a.kind != b.kind )
		return false;

	if ( a.kind == type_kind::POINTER )
		return a.length == b.length && c_types_agree ( t, a.base, b.base );

	if ( a.kind == type_kind::ARRAY )
		return ( a.length < 0 || b.length < 0 || a.length == b.length ) && c_types_agree ( t, a.base, b.base );

	if ( a.kind != type_kind::FUNCTION )
		return types_unqualified ( t.types, one ) == types_unqualified ( t.types, other );

	if ( !c_types_agree ( t, a.base, b.base ) )
		return false;

	if ( c_open_parameters ( t, one ) || c_open_parameters ( t, other ) )
		return true;

	if ( a.count != b.count || a.variadic != b.variadic )
		return false;

	for ( int32_t i = 0; i < a.count; i++ )
		if ( !c_types_agree ( t, t.types.lists [ a.first + i ], t.types.lists [ b.first + i ] ) )
			return false;

	return true;

}

bool code::c_functions_agree ( translation& t, int32_t one, int32_t other ) {

	const type_entry a = types_at ( t.types, one );
	const type_entry b = types_at ( t.types, other );

	if ( !convert_as_c_does ( t, a.base, b.base ) || ( types_kind ( t.types, a.base ) == type_kind::VOID ) != ( types_kind ( t.types, b.base ) == type_kind::VOID ) )
		return false;

	if ( c_open_parameters ( t, one ) || c_open_parameters ( t, other ) )
		return true;

	if ( a.count != b.count || a.variadic != b.variadic )
		return false;

	for ( int32_t i = 0; i < a.count; i++ )
		if ( !convert_as_c_does ( t, t.types.lists [ a.first + i ], t.types.lists [ b.first + i ] ) )
			return false;

	return true;

}

int32_t code::c_find_function ( const translation& t, int32_t scope, int32_t name ) {

	int32_t found = scopes_head ( t, scope, name );

	return found >= 0 && t.symbols [ found ].kind == symbol_kind::FUNCTION ? t.symbols [ found ].entity : -1;

}

bool code::c_declare_again ( translation& t, int32_t function_index, const specifiers& given, const declarator& named ) {

	function& made = t.functions [ function_index ];

	if ( ( !given.is_inline || given.is_extern ) && ( made.flags & FUNCTION_INLINE ) && ( made.flags & FUNCTION_INTERNAL ) == 0 ) {

		made.flags |= FUNCTION_USED;

		if ( made.symbol >= 0 )
			t.module.symbols [ made.symbol ].kept = true;

		if ( made.flags & FUNCTION_DEFINED )
			calls_request ( t, function_index, made.place );

	}

	if ( made.type == named.type )
		return true;

	if ( !c_functions_agree ( t, made.type, named.type ) ) {

		stock::writer message;

		message.add ( names_letters ( t.names, named.name ) ).add ( " was declared before as " );
		scopes_write_type ( t, made.type, message );
		message.add ( ", not " );
		scopes_write_type ( t, named.type, message );
		read_problem ( t, named.place, message );

		return false;

	}

	if ( c_open_parameters ( t, named.type ) )
		return true;

	made.type = named.type;
	made.parameter_types = named.parameter_types;
	made.spelled_types = named.spelled_types;
	made.parameter_names = named.parameter_names;
	made.spelled_result = types_at ( t.types, named.type ).base;
	made.defaults_first = named.defaults_first;
	made.defaults_end = named.defaults_end;

	return true;

}

int32_t code::c_called ( translation& t, const operand& callee, int32_t given, int32_t place ) {

	stock::writer message;

	if ( callee.symbol < 0 || t.symbols [ callee.symbol ].kind != symbol_kind::FUNCTION ) {

		message.add ( names_letters ( t.names, callee.name ) ).add ( " is not declared" );
		read_problem ( t, place, message );

		return -1;

	}

	int32_t function_index = t.symbols [ callee.symbol ].entity;
	const type_entry& type = types_at ( t.types, t.functions [ function_index ].type );

	if ( given == type.count || ( given > type.count && type.variadic ) )
		return function_index;

	message.add ( names_letters ( t.names, t.functions [ function_index ].name ) ).add ( " takes " ).number ( type.count ).add ( type.count == 1 ? " argument" : " arguments" );
	message.add ( type.variadic ? " or more but " : " but " ).number ( given ).add ( given == 1 ? " was given" : " were given" );
	read_problem ( t, place, message );

	return -1;

}

bool code::c_named_parameters ( translation& t, declarator& out, stock::list < int32_t >& types ) {

	const piece& first = read_peek ( t );
	int32_t known = first.kind == token_kind::NAME ? scopes_find ( t, t.current, first.name ) : -1;

	if ( t.c_year == 0 || t.c_year >= 2023 || first.kind != token_kind::NAME || first.name < KEYWORD_FINAL || !( read_mark ( t, ",", 1 ) || read_mark ( t, ")", 1 ) ) || ( known >= 0 && t.symbols [ known ].kind == symbol_kind::TYPE ) )
		return false;

	do {

		out.parameter_names.push ( read_name ( t ) );
		types.push ( types_builtin ( type_kind::INT ) );

	} while ( read_take_mark ( t, "," ) );

	read_expect ( t, ")" );

	while ( !read_end ( t ) && !read_mark ( t, "{" ) ) {

		specifiers given;

		if ( !declarations_specifiers ( t, given ) || given.type == 0 ) {

			read_problem ( t, t.at, "expected the type of a parameter" );

			return true;

		}

		do {

			declarator named;

			if ( !declarations_declarator ( t, given.type, named, false ) )
				return true;

			int32_t place = out.parameter_names.find ( named.name );

			if ( place >= 0 )
				types [ place ] = types_kind ( t.types, named.type ) == type_kind::FLOAT ? types_builtin ( type_kind::DOUBLE ) : named.type;
			else
				read_problem ( t, named.place, "this names no parameter" );

		} while ( read_take_mark ( t, "," ) );

		read_expect ( t, ";" );

	}

	for ( int32_t i = 0; i < types.count ( ); i++ ) {

		types [ i ] = declarations_take_parameter ( t, types [ i ], out );
		out.defaults_first.push ( -1 );
		out.defaults_end.push ( -1 );

	}

	return true;

}

int64_t code::c_step ( translation& t, int32_t type ) {

	type_kind kind = types_kind ( t.types, type );

	return t.c_year > 0 && ( kind == type_kind::VOID || kind == type_kind::FUNCTION ) ? 1 : scopes_size ( t, type );

}

bool code::c_is_null ( const translation& t, const operand& value ) {

	return t.c_year > 0 && value.kind == operand_kind::CONSTANT && value.number == 0 && value.global < 0 && types_is_pointer ( t.types, value.type ) && types_at ( t.types, value.type ).base == types_builtin ( type_kind::VOID );

}

void code::c_leave_open ( translation& t, int32_t variable_index, const specifiers& given, const declarator& named ) {

	open_variable made;

	made.variable = variable_index;
	made.token = t.at;
	t.open_variables.push ( made );
	declarations_mark ( t, t.variables [ variable_index ].symbol, given, named );
	t.variables [ variable_index ].place = named.place;

}

void code::c_close_open ( translation& t ) {

	for ( const open_variable& one : t.open_variables ) {

		int32_t symbol = t.variables [ one.variable ].symbol;
		int32_t type = t.variables [ one.variable ].type;

		if ( t.module.symbols [ symbol ].defined )
			continue;

		if ( types_kind ( t.types, type ) == type_kind::ARRAY && types_at ( t.types, type ).length < 0 )
			type = types_array ( t.types, types_at ( t.types, type ).base, 1 );

		int32_t align = t.module.symbols [ symbol ].align;
		stock::text section = t.module.symbols [ symbol ].section;

		t.at = one.token;
		t.variables [ one.variable ].type = type;

		if ( !scopes_complete ( t, type, t.variables [ one.variable ].place ) || !initialize_global ( t, symbol, type, t.variables [ one.variable ].place ) )
			continue;

		t.module.symbols [ symbol ].align = stock::max ( t.module.symbols [ symbol ].align, align );
		t.module.symbols [ symbol ].section = section;

	}

}