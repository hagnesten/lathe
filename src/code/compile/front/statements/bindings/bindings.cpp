#include "code/compile/front/statements/bindings/bindings.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/statements/locals/locals.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/types/types.h"

int32_t code::statements_std_template ( translation& t, const char* name ) {

	if ( t.std_scope < 0 )
		return -1;

	int32_t found = scopes_find_here ( t, t.std_scope, names_intern ( t.names, name ) );

	if ( found < 0 || t.symbols [ found ].kind != symbol_kind::TEMPLATE )
		return -1;

	return t.symbols [ found ].entity;

}

void code::statements_bind_tuple ( translation& t, const stock::list < int32_t >& names, const stock::list < int32_t >& places, const operand& whole, int32_t place ) {

	int32_t type = types_unqualified ( t.types, whole.type );
	const type_entry shape = types_at ( t.types, type );
	uint8_t qualifiers = types_at ( t.types, whole.type ).qualifiers;

	if ( shape.kind == type_kind::ARRAY ) {

		if ( shape.length != names.count ( ) ) {

			read_problem ( t, place, "the number of names does not match the array" );

			return;

		}

		int64_t size = scopes_size ( t, shape.base );

		for ( int32_t i = 0; i < names.count ( ); i++ ) {

			operand element;

			element.kind = operand_kind::ADDRESS;
			element.lvalue = true;
			element.type = shape.base;
			element.value = lower_offset ( t, whole.value, i * size );
			statements_bind_reference ( t, names [ i ], types_reference ( t.types, shape.base ), element, places [ i ] );

		}

		return;

	}

	if ( shape.kind != type_kind::RECORD ) {

		read_problem ( t, place, "structured bindings need an array or a class" );

		return;

	}

	int32_t size_template = statements_std_template ( t, "tuple_size" );
	int32_t count = -1;

	if ( size_template >= 0 ) {

		stock::list < template_argument > raw;
		stock::list < template_argument > arguments;
		template_argument one;

		one.kind = argument_kind::TYPE;
		one.type = type;
		raw.push ( one );

		if ( templates_normalize ( t, size_template, raw, arguments, place ) ) {

			int32_t size_type = instances_class ( t, size_template, arguments.data ( ), arguments.count ( ), place );
			const type_entry size_shape = types_at ( t.types, size_type );

			instances_finish ( t, size_type );

			if ( size_shape.kind == type_kind::RECORD && t.records [ size_shape.entity ].complete ) {

				int32_t found = scopes_find_here ( t, t.records [ size_shape.entity ].members, names_intern ( t.names, "value" ) );

				if ( found >= 0 && ( t.symbols [ found ].kind == symbol_kind::ENUMERATOR || t.symbols [ found ].kind == symbol_kind::VALUE ) )
					count = static_cast < int32_t > ( t.symbols [ found ].value );

			}

		}

	}

	if ( count < 0 ) {

		const record& made = t.records [ shape.entity ];

		if ( made.fields.count ( ) != names.count ( ) ) {

			read_problem ( t, place, "the number of names does not match the class's fields" );

			return;

		}

		for ( int32_t i = 0; i < names.count ( ); i++ ) {

			const field member = t.fields [ t.records [ shape.entity ].fields [ i ] ];
			operand element;

			element.kind = operand_kind::ADDRESS;
			element.lvalue = true;
			element.type = types_qualified ( t.types, member.type, qualifiers );
			element.value = lower_offset ( t, whole.value, member.offset );

			int32_t bound = statements_bind_reference ( t, names [ i ], types_reference ( t.types, element.type ), element, places [ i ] );

			if ( bound >= 0 )
				t.variables [ bound ].bits = member.bits;

		}

		return;

	}

	if ( count != names.count ( ) ) {

		stock::writer message;

		message.add ( "this binds " ).number ( names.count ( ) ).add ( " names but the type has " ).number ( count ).add ( " parts" );
		read_problem ( t, place, message );

		return;

	}

	int32_t element_template = statements_std_template ( t, "tuple_element" );
	int32_t get_name = names_intern ( t.names, "get" );
	int32_t getter = scopes_find_here ( t, t.records [ shape.entity ].members, get_name );

	if ( element_template < 0 || getter < 0 || t.symbols [ getter ].kind != symbol_kind::TEMPLATE ) {

		read_problem ( t, place, "a tuple-like class needs std::tuple_element and a member get < i > ( )" );

		return;

	}

	for ( int32_t i = 0; i < count; i++ ) {

		stock::list < template_argument > raw;
		stock::list < template_argument > arguments;
		template_argument index;
		template_argument whole_type;

		index.kind = argument_kind::VALUE;
		index.type = types_builtin ( type_kind::ULLONG );
		index.value = i;
		whole_type.kind = argument_kind::TYPE;
		whole_type.type = type;
		raw.push ( index );
		raw.push ( whole_type );

		if ( !templates_normalize ( t, element_template, raw, arguments, place ) )
			return;

		int32_t element_record = instances_class ( t, element_template, arguments.data ( ), arguments.count ( ), place );
		const type_entry element_shape = types_at ( t.types, element_record );

		if ( element_shape.kind != type_kind::RECORD ) {

			read_problem ( t, place, "std::tuple_element has no definition for this type" );

			return;

		}

		int32_t found = scopes_find_here ( t, qualify_scope_of_type ( t, element_record ), names_intern ( t.names, "type" ) );

		if ( found < 0 || t.symbols [ found ].kind != symbol_kind::TYPE ) {

			read_problem ( t, place, "std::tuple_element has no type member" );

			return;

		}

		int32_t element_type = t.symbols [ found ].type;
		operand callee;
		stock::list < operand > none;
		template_argument explicit_index = index;

		callee.kind = operand_kind::OVERLOADS;
		callee.symbol = getter;
		callee.object = whole.value;
		callee.object_type = whole.type;
		callee.type = types_builtin ( type_kind::VOID );
		callee.explicit_first = types_store_arguments ( t.types, &explicit_index, 1 );
		callee.explicit_count = 1;

		operand got = calls_invoke ( t, callee, none, places [ i ] );

		if ( expressions_is_bad ( got ) )
			return;

		int32_t reference = types_is_reference ( t.types, element_type ) ? types_reference ( t.types, types_referred ( t.types, element_type ) ) : types_reference ( t.types, types_qualified ( t.types, element_type, TYPES_CONST ) );

		if ( !types_is_reference ( t.types, element_type ) && got.kind == operand_kind::ADDRESS )
			got.lvalue = true;

		statements_bind_reference ( t, names [ i ], reference, got, places [ i ] );

	}

}

void code::statements_structured ( translation& t, bool by_reference, const operand* given, int32_t place ) {

	stock::list < int32_t > names;
	stock::list < int32_t > places;

	t.at++;

	while ( !read_end ( t ) && !read_mark ( t, "]" ) ) {

		places.push ( t.at );

		int32_t name = read_name ( t );

		if ( name < 0 ) {

			read_skip_statement ( t );

			return;

		}

		names.push ( name );

		if ( !read_take_mark ( t, "," ) )
			break;

	}

	if ( !read_expect ( t, "]" ) || names.empty ( ) ) {

		read_skip_statement ( t );

		return;

	}

	operand value;

	if ( given ) {

		value = *given;

	} else if ( read_take_mark ( t, "=" ) ) {

		value = expressions_assignment ( t );

	} else if ( read_take_mark ( t, "{" ) ) {

		value = expressions_assignment ( t );
		read_expect ( t, "}" );

	} else {

		read_problem ( t, place, "structured bindings need a value" );
		read_skip_statement ( t );

		return;

	}

	if ( expressions_is_bad ( value ) ) {

		if ( !given )
			read_skip_statement ( t );

		return;

	}

	operand whole = value;

	if ( by_reference ) {

		if ( value.kind != operand_kind::ADDRESS ) {

			read_problem ( t, place, "auto& [ ] needs a value with an address" );

			return;

		}

	} else if ( !( value.kind == operand_kind::ADDRESS && !value.lvalue ) ) {

		operand copy = expressions_temporary ( t, value.type, place );

		if ( expressions_is_bad ( copy ) )
			return;

		expressions_store ( t, copy.value, copy.type, { }, value, place );
		whole = copy;

	}

	whole.lvalue = true;
	statements_bind_tuple ( t, names, places, whole, place );

	if ( !given )
		read_expect ( t, ";" );

}