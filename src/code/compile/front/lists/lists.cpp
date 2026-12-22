#include "code/compile/front/lists/lists.h"
#include "code/compile/front/aggregates/aggregates.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/deduction/deduction.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/values/values.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/narrowing/narrowing.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/statics/statics.h"
#include "code/compile/front/types/types.h"
#include "stock/memory/bytes/bytes.h"

int32_t code::lists_element ( translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, types_unqualified ( t.types, type ) );
	int32_t from = -1;
	int32_t first = one.first;

	if ( one.kind == type_kind::TEMPLATE_ID ) {

		from = one.entity;

	} else if ( one.kind == type_kind::RECORD && one.entity >= 0 ) {

		from = t.records [ one.entity ].template_index;
		first = t.records [ one.entity ].arguments_first;

	}

	if ( from < 0 || t.templates [ from ].scope != t.std_scope || !names_is ( t.names, t.templates [ from ].name, LISTS_NAME ) )
		return 0;

	return t.types.arguments [ first ].type;

}

int32_t code::lists_taken ( translation& t, int32_t function_index ) {

	const type_entry one = types_at ( t.types, t.functions [ function_index ].type );

	if ( one.count == 0 )
		return 0;

	int32_t type = types_unqualified ( t.types, types_referred ( t.types, t.types.lists [ one.first ] ) );

	return lists_element ( t, type ) != 0 ? type : 0;

}

bool code::lists_values ( translation& t, const operand& given, stock::list < operand >& out ) {

	int32_t back = t.at;
	int32_t failures = t.quiet_failures;
	bool discard = t.discard;

	t.at = static_cast < int32_t > ( given.number );
	t.discard = true;
	t.quiet++;

	bool fine = initialize_braced_arguments ( t, out ) && t.quiet_failures == failures;

	t.quiet--;
	t.quiet_failures = failures;
	t.discard = discard;
	t.at = back;

	return fine;

}

int32_t code::lists_decayed ( translation& t, const operand& value ) {

	return value.kind == operand_kind::BRACED ? 0 : closures_deduce ( t, types_auto ( t.types ), value );

}

int32_t code::lists_choose ( translation& t, int32_t symbol, const operand& given ) {

	overload_set found;
	operand callee;

	for ( int32_t walk = symbol; walk >= 0; walk = t.symbols [ walk ].next ) {

		const code::symbol one = t.symbols [ walk ];
		overload_candidate made;

		if ( one.kind == symbol_kind::FUNCTION ) {

			made.function = one.entity;

		} else if ( one.kind == symbol_kind::TEMPLATE ) {

			made.template_index = one.entity;
			made.function = overloads_from_template ( t, one.entity, callee, &given, 1, given.place );

		}

		if ( made.function >= 0 && lists_taken ( t, made.function ) != 0 && overloads_viable ( t, made.function, nullptr, &given, 1, made.fits ) )
			found.candidates.push ( stock::move ( made ) );

	}

	int32_t best = overloads_best ( t, found );

	return best == OVERLOADS_NONE ? 0 : lists_taken ( t, found.candidates [ best == OVERLOADS_TIE ? 0 : best ].function );

}

int32_t code::lists_choose_constructor ( translation& t, int32_t type, const operand& given ) {

	int32_t constructors = initialize_constructors ( t, type );

	if ( constructors < 0 || lists_element ( t, type ) != 0 )
		return 0;

	if ( piece_mark ( t.tokens [ static_cast < int32_t > ( given.number ) + 1 ], "}" ) ) {

		operand callee;
		overload_set empty;

		callee.symbol = constructors;
		overloads_gather ( t, callee, nullptr, nullptr, 0, given.place, { }, empty );

		if ( !empty.candidates.empty ( ) )
			return 0;

	}

	return lists_choose ( t, constructors, given );

}

int32_t code::lists_choose_operator ( translation& t, uint32_t mark, int32_t type ) {

	if ( !types_is_record ( t.types, type ) || !read_mark ( t, "{" ) )
		return 0;

	stock::writer spelled;
	operand given;
	int32_t members = t.records [ types_at ( t.types, types_unqualified ( t.types, type ) ).entity ].members;

	spelled.add ( "operator" );
	expressions_mark_text ( mark, spelled );
	given.kind = operand_kind::BRACED;
	given.number = t.at;
	given.place = t.at;

	return lists_choose ( t, scopes_head ( t, members, names_intern ( t.names, spelled.get ( ), spelled.size ( ) ) ), given );

}

bool code::lists_deduce ( translation& t, int32_t pattern, const operand& given, stock::list < template_argument >& bound, stock::list < uint8_t >& known ) {

	int32_t wanted = types_unqualified ( t.types, types_referred ( t.types, pattern ) );
	int32_t element = lists_element ( t, wanted );
	bool array = element == 0 && types_kind ( t.types, wanted ) == type_kind::ARRAY;
	stock::list < operand > values;

	if ( element == 0 && !array )
		return true;

	if ( !lists_values ( t, given, values ) )
		return false;

	const type_entry shape = types_at ( t.types, wanted );

	for ( const operand& value : values )
		if ( !deduction_argument ( t, types_unqualified ( t.types, array ? shape.base : element ), value, bound, known ) )
			return false;

	return !array || deduction_length ( t.types, shape.length, values.count ( ), bound, known );

}

int32_t code::lists_auto ( translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, type );

	if ( one.kind != type_kind::AUTO || one.entity != -1 || !read_mark ( t, "=" ) || !read_mark ( t, "{", 1 ) )
		return type;

	int32_t list = lists_of ( t, t.at + 1 );

	return list == 0 ? 0 : types_qualified ( t.types, list, one.qualifiers );

}

int32_t code::lists_of ( translation& t, int32_t place ) {

	stock::list < operand > values;
	operand given;
	template_argument element;
	int32_t found = t.std_scope < 0 ? -1 : scopes_find_here ( t, t.std_scope, names_intern ( t.names, LISTS_NAME ) );

	if ( found < 0 || t.symbols [ found ].kind != symbol_kind::TEMPLATE ) {

		read_problem ( t, place, "auto takes a list of values as std::initializer_list; include <initializer_list>" );

		return 0;

	}

	given.kind = operand_kind::BRACED;
	given.number = place;

	if ( lists_values ( t, given, values ) && !values.empty ( ) )
		element.type = lists_decayed ( t, values [ 0 ] );

	for ( const operand& value : values )
		if ( lists_decayed ( t, value ) != element.type )
			element.type = 0;

	if ( element.type == 0 ) {

		read_problem ( t, place, "auto needs values of one type in { } to make a list of them" );

		return 0;

	}

	return instances_class ( t, t.symbols [ found ].entity, &element, 1, place );

}

bool code::lists_constants ( translation& t, const stock::list < operand >& values, int32_t element, stock::list < uint8_t >& bytes ) {

	int32_t plain = types_unqualified ( t.types, element );
	int32_t size = static_cast < int32_t > ( scopes_size ( t, plain ) );

	if ( !types_is_arithmetic ( t.types, plain ) && types_kind ( t.types, plain ) != type_kind::ENUM )
		return false;

	bytes.fill ( size * values.count ( ), 0 );

	for ( int32_t i = 0; i < values.count ( ); i++ ) {

		if ( values [ i ].kind != operand_kind::CONSTANT || values [ i ].global >= 0 || narrowing_loses ( t, values [ i ], plain ) )
			return false;

		operand value = convert_to ( t, values [ i ], plain, values [ i ].place, false );

		if ( value.kind != operand_kind::CONSTANT )
			return false;

		initialize_write_number ( t, plain, value, bytes.data ( ) + i * size );

	}

	return true;

}

code::init_place code::lists_storage ( translation& t, const init_place& at, int32_t array, bool& local, int32_t place ) {

	const ir_function* into = lower_function ( t );
	int64_t size = scopes_size ( t, array );
	int32_t align = scopes_align ( t, array );
	int32_t owner = at.symbol >= 0 ? at.symbol : at.address >= 0 && into->values [ at.address ].op == ir_op::SYMBOL ? static_cast < int32_t > ( into->values [ at.address ].number ) : -1;
	init_place made;

	local = owner < 0;

	if ( local ) {

		made.address = lower_slot ( t, size, align );

		return made;

	}

	stock::writer name;

	name.add ( t.module.symbols [ owner ].name ).add ( "@list" ).number ( at.offset );

	int32_t symbol = statics_data ( t, name, size, align, owner );

	if ( at.symbol >= 0 ) {

		t.module.symbols [ symbol ].kind = ir_symbol_kind::READ_ONLY;
		made.symbol = symbol;

		return made;

	}

	made.address = lower_symbol ( t, symbol );

	if ( cleanup_needed ( t, array ) ) {

		int32_t index = t.variables.count ( );
		variable& kept = t.variables.emplace ( );

		kept.type = array;
		kept.storage = storage_kind::GLOBAL;
		kept.symbol = symbol;
		kept.place = place;
		statics_at_exit ( t, index, place );

	}

	return made;

}

void code::lists_point ( translation& t, const init_place& at, int32_t type, const init_place& backing, int64_t count ) {

	const stock::list < int32_t > fields = t.records [ types_at ( t.types, types_unqualified ( t.types, type ) ).entity ].fields;
	const field first = t.fields [ fields [ 0 ] ];
	const field last = t.fields [ fields [ 1 ] ];
	bool pointers = types_is_pointer ( t.types, last.type );
	int64_t end = count * scopes_size ( t, lists_element ( t, type ) );

	if ( at.symbol >= 0 ) {

		initialize_relocate ( t, at.symbol, at.offset + first.offset, backing.symbol, 0 );

		if ( pointers )
			initialize_relocate ( t, at.symbol, at.offset + last.offset, backing.symbol, end );
		else
			stock::bytes_copy ( t.module.symbols [ at.symbol ].bytes.data ( ) + at.offset + last.offset, &count, 8 );

		return;

	}

	int32_t address = initialize_address ( t, at );

	lower_store ( t, lower_offset ( t, address, first.offset ), backing.address );

	int32_t to = lower_offset ( t, address, last.offset );

	lower_store ( t, to, pointers ? lower_offset ( t, backing.address, end ) : lower_constant ( t, ir_type::I64, count ) );

}

bool code::lists_build ( translation& t, const init_place& at, int32_t type, int32_t place ) {

	stock::list < operand > values;
	stock::list < uint8_t > bytes;
	operand given;
	int32_t element = lists_element ( t, type );

	given.kind = operand_kind::BRACED;
	given.number = t.at;

	if ( !lists_values ( t, given, values ) )
		return initialize_braced_arguments ( t, values );

	if ( values.empty ( ) ) {

		initialize_zero ( t, at, type, scopes_size ( t, type ) );
		read_skip_balanced ( t );

		return true;

	}

	if ( values.count ( ) == 1 && values [ 0 ].kind != operand_kind::BRACED && convert_same_unqualified ( t, values [ 0 ].type, type ) ) {

		values.clear ( );

		if ( !initialize_braced_arguments ( t, values ) )
			return false;

		initialize_from ( t, at, type, values [ 0 ], place );

		return true;

	}

	for ( const operand& value : values ) {

		if ( overloads_fit ( t, value, element ).rank != CONVERT_NONE )
			continue;

		stock::writer message;

		message.add ( "a value in this list does not convert to " );
		scopes_write_type ( t, element, message );
		read_problem ( t, value.place, message );
		read_skip_balanced ( t );

		return false;

	}

	init_place backing;

	if ( at.symbol < 0 && lists_constants ( t, values, element, bytes ) ) {

		if ( lower_live ( t ) )
			backing.address = lower_symbol ( t, expressions_string_symbol ( t, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), scopes_align ( t, element ) ) );

		read_skip_balanced ( t );
		lists_point ( t, at, type, backing, values.count ( ) );

		return true;

	}

	int32_t array = types_array ( t.types, types_qualified ( t.types, element, TYPES_CONST ), values.count ( ) );

	if ( !scopes_complete ( t, array, place ) )
		return false;

	bool local = false;

	backing = lists_storage ( t, at, array, local, place );

	if ( !aggregates_braced ( t, backing, array, place ) )
		return false;

	if ( local && at.keeps )
		cleanup_push ( t, backing.address, array );
	else if ( local )
		cleanup_temporary ( t, backing.address, array );

	lists_point ( t, at, type, backing, values.count ( ) );

	return true;

}

code::operand code::lists_operand ( translation& t, int32_t type, bool keeps, int32_t place ) {

	if ( type == 0 ) {

		read_skip_balanced ( t );

		return expressions_bad ( );

	}

	instances_finish ( t, type );

	operand made = expressions_temporary ( t, type, place );
	init_place at;

	at.address = made.value;
	at.keeps = keeps;


	if ( expressions_is_bad ( made ) || !lists_build ( t, at, type, place ) )
		return expressions_bad ( );

	cleanup_temporary ( t, made.value, made.type );

	return made;

}

bool code::lists_arguments ( translation& t, int32_t type, stock::list < operand >& out ) {

	operand given;

	given.kind = operand_kind::BRACED;
	given.number = t.at;
	given.place = t.at;

	int32_t list = lists_choose_constructor ( t, type, given );

	if ( list == 0 )
		return initialize_braced_arguments ( t, out );

	out.push ( lists_operand ( t, list, false, t.at ) );

	return !expressions_is_bad ( out.back ( ) );

}