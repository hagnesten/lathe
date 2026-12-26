#include "code/compile/front/statements/bindings/bindings.h"
#include "code/compile/front/expressions/primary/primary.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/expressions/access/access.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/statements/locals/locals.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/types/types.h"

void code::statements_structured ( translation& t, int32_t type, const operand* given, int32_t place ) {

	bound_names made;
	operand whole;

	if ( statements_bound_value ( t, type, given, place, made, whole ) ) {

		statements_bind_all ( t, made, whole, place );

		if ( !given )
			read_expect ( t, ";" );

	} else if ( !given ) {

		read_skip_statement ( t );

	}

}

bool code::statements_binds_next ( translation& t, int32_t type ) {

	bool refers = read_mark ( t, "&" ) || read_mark ( t, "&&" );

	return types_kind ( t.types, types_unqualified ( t.types, type ) ) == type_kind::AUTO && read_mark ( t, "[", refers ? 1 : 0 );

}

bool code::statements_bound_value ( translation& t, int32_t type, const operand* given, int32_t place, bound_names& names, operand& whole ) {

	operand value;
	type_kind by = read_take_mark ( t, "&" ) ? type_kind::REFERENCE : read_take_mark ( t, "&&" ) ? type_kind::RVALUE : type_kind::NONE;

	if ( !statements_bound_names ( t, names ) )
		return false;

	if ( given ) {

		value = *given;

	} else if ( read_take_mark ( t, "=" ) ) {

		value = expressions_assignment ( t );

	} else if ( read_mark ( t, "{" ) || read_mark ( t, "(" ) ) {

		const char* close = read_mark ( t, "{" ) ? "}" : ")";

		t.at++;
		value = expressions_assignment ( t );
		read_expect ( t, close );

	} else {

		read_problem ( t, place, "structured bindings need a value" );

	}

	return !expressions_is_bad ( value ) && statements_bound_whole ( t, value, types_qualifiers ( t.types, type ), by, place, whole );

}

bool code::statements_bound_names ( translation& t, bound_names& out ) {

	t.at++;

	while ( !read_end ( t ) && !read_mark ( t, "]" ) ) {

		out.places.push ( t.at );
		out.names.push ( read_name ( t ) );

		if ( out.names.back ( ) < 0 )
			return false;

		if ( !read_take_mark ( t, "," ) )
			break;

	}

	return read_expect ( t, "]" ) && !out.names.empty ( );

}

bool code::statements_bound_whole ( translation& t, const operand& value, uint8_t qualifiers, type_kind by, int32_t place, operand& out ) {

	int32_t type = types_qualified ( t.types, by == type_kind::NONE ? types_unqualified ( t.types, value.type ) : value.type, qualifiers );
	bool moves = by == type_kind::RVALUE && !value.lvalue;
	int32_t index = by == type_kind::NONE ? statements_adopt ( t, -1, type, value, place ) : statements_bind_reference ( t, -1, moves ? types_rvalue ( t.types, type ) : types_reference ( t.types, type ), value, place );

	if ( index < 0 )
		return false;

	out = expressions_variable ( t, index, place );
	out.lvalue = by != type_kind::NONE && !moves;

	return true;

}

void code::statements_bind_all ( translation& t, const bound_names& given, const operand& whole, int32_t place ) {

	const type_entry shape = types_at ( t.types, whole.type );

	if ( shape.kind == type_kind::ARRAY ) {

		if ( shape.length != given.names.count ( ) ) {

			read_problem ( t, place, "the number of names does not match the array" );

			return;

		}

		int64_t size = scopes_size ( t, shape.base );

		for ( int32_t i = 0; i < given.names.count ( ); i++ ) {

			operand part = whole;

			part.type = shape.base;
			part.value = lower_offset ( t, whole.value, i * size );
			part.lvalue = true;

			if ( !statements_bind_part ( t, given, i, part, shape.base ) )
				return;

		}

		return;

	}

	if ( shape.kind != type_kind::RECORD ) {

		read_problem ( t, place, "structured bindings need an array or a class" );

		return;

	}

	int32_t count = statements_tuple_size ( t, whole.type, place );

	if ( count < 0 ) {

		statements_bind_fields ( t, given, whole, shape.entity, place );

	} else if ( count == given.names.count ( ) ) {

		statements_bind_tuple ( t, given, whole, place );

	} else {

		stock::writer message;

		message.add ( "this binds " ).number ( given.names.count ( ) ).add ( " names but the type has " ).number ( count ).add ( " parts" );
		read_problem ( t, place, message );

	}

}

bool code::statements_bind_part ( translation& t, const bound_names& given, int32_t index, const operand& part, int32_t declared ) {

	int32_t type = part.lvalue ? types_reference ( t.types, part.type ) : types_rvalue ( t.types, part.type );
	int32_t bound = statements_bind_reference ( t, given.names [ index ], type, part, given.places [ index ] );

	if ( bound < 0 )
		return false;

	t.variables [ bound ].declared = declared;

	return true;

}

void code::statements_bind_fields ( translation& t, const bound_names& given, const operand& whole, int32_t record_index, int32_t place ) {

	int32_t holder = record_index;
	operand object = whole;

	while ( t.records [ holder ].fields.empty ( ) && t.records [ holder ].bases.count ( ) == 1 )
		holder = t.records [ holder ].bases [ 0 ];

	if ( t.records [ holder ].fields.count ( ) != given.names.count ( ) ) {

		read_problem ( t, place, "the number of names does not match the class's fields" );

		return;

	}

	object.lvalue = true;

	for ( int32_t i = 0; i < given.names.count ( ); i++ ) {

		int32_t index = t.records [ holder ].fields [ i ];
		int32_t declared = t.fields [ index ].type;
		operand part = expressions_field ( t, object, index, given.places [ i ] );
		bit_span bits = part.bits;

		part.bits = bit_span ( );

		if ( !statements_bind_part ( t, given, i, part, types_is_reference ( t.types, declared ) ? declared : part.type ) )
			return;

		t.variables.back ( ).bits = bits;

	}

}

int32_t code::statements_std_class ( translation& t, const char* name, const template_argument* arguments, int32_t count, int32_t place ) {

	int32_t found = t.std_scope < 0 ? -1 : scopes_find_here ( t, t.std_scope, names_intern ( t.names, name ) );
	stock::list < template_argument > raw;
	stock::list < template_argument > settled;

	if ( found < 0 || t.symbols [ found ].kind != symbol_kind::TEMPLATE )
		return -1;

	raw.add ( arguments, count );

	if ( !templates_normalize ( t, t.symbols [ found ].entity, raw, settled, place ) )
		return -1;

	int32_t type = instances_class ( t, t.symbols [ found ].entity, settled.data ( ), settled.count ( ), place );

	instances_finish ( t, type );

	const type_entry shape = types_at ( t.types, type );

	return shape.kind == type_kind::RECORD && t.records [ shape.entity ].complete ? shape.entity : -1;

}

int32_t code::statements_tuple_size ( translation& t, int32_t type, int32_t place ) {

	template_argument whole;

	whole.type = type;

	int32_t made = statements_std_class ( t, "tuple_size", &whole, 1, place );
	int32_t found = made < 0 ? -1 : scopes_find_here ( t, t.records [ made ].members, names_intern ( t.names, "value" ) );

	if ( found < 0 )
		return -1;

	if ( t.symbols [ found ].kind == symbol_kind::VARIABLE )
		return static_cast < int32_t > ( t.variables [ t.symbols [ found ].entity ].number );

	return static_cast < int32_t > ( t.symbols [ found ].value );

}

int32_t code::statements_tuple_element ( translation& t, int32_t type, const template_argument& index, int32_t place ) {

	template_argument given [ 2 ];

	given [ 0 ] = index;
	given [ 1 ].type = type;

	int32_t made = statements_std_class ( t, "tuple_element", given, 2, place );
	int32_t found = made < 0 ? -1 : scopes_find_here ( t, t.records [ made ].members, names_intern ( t.names, "type" ) );

	if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::TYPE )
		return t.symbols [ found ].type;

	read_problem ( t, place, "a class with std::tuple_size needs std::tuple_element with a type for each part" );

	return 0;

}

void code::statements_bind_tuple ( translation& t, const bound_names& given, const operand& whole, int32_t place ) {

	int32_t get = names_intern ( t.names, "get" );
	int32_t getter = scopes_find_here ( t, t.records [ types_at ( t.types, whole.type ).entity ].members, get );
	bool member = getter >= 0 && t.symbols [ getter ].kind == symbol_kind::TEMPLATE;
	operand callee;

	callee.kind = operand_kind::OVERLOADS;
	callee.type = types_builtin ( type_kind::VOID );
	callee.explicit_count = 1;
	callee.name = get;
	callee.lvalue = true;

	if ( member ) {

		callee.name = -1;
		callee.symbol = getter;
		callee.object = whole.value;
		callee.object_type = whole.type;
		callee.lvalue = whole.lvalue;

	}

	for ( int32_t i = 0; i < given.names.count ( ); i++ ) {

		template_argument index;
		stock::list < operand > arguments;

		index.kind = argument_kind::VALUE;
		index.type = types_size_type ( t.types );
		index.value = i;

		int32_t declared = statements_tuple_element ( t, whole.type, index, place );

		if ( declared == 0 )
			return;

		callee.explicit_first = types_store_arguments ( t.types, &index, 1 );

		if ( !member )
			arguments.push ( whole );

		operand part = calls_invoke ( t, callee, arguments, given.places [ i ] );

		if ( expressions_is_bad ( part ) || !statements_bind_part ( t, given, i, part, declared ) )
			return;

	}

}