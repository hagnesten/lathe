#include "code/compile/front/expressions/lambdas/lambdas.h"
#include "code/compile/front/declarations/classes/classes.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/primary/primary.h"
#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/statements/bodies/bodies.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

int32_t code::expressions_closure_field ( translation& t, int32_t record_index, int32_t name, int32_t type, int32_t place ) {

	int64_t size = scopes_size ( t, type );
	int32_t align = scopes_align ( t, type );
	int64_t offset = ( t.records [ record_index ].size + align - 1 ) / align * align;
	int32_t index = t.fields.count ( );
	field& made = t.fields.emplace ( );

	made.name = name;
	made.type = type;
	made.record = record_index;
	made.offset = offset;
	made.place = place;
	t.records [ record_index ].fields.push ( index );
	t.records [ record_index ].size = offset + ( size > 0 ? size : 0 );

	if ( align > t.records [ record_index ].align )
		t.records [ record_index ].align = align;

	return index;

}

code::operand code::expressions_lambda ( translation& t ) {

	int32_t place = t.at;

	if ( t.emit < 0 ) {

		read_problem ( t, place, "a lambda is only allowed inside a function" );
		read_skip_balanced ( t );

		return expressions_bad ( );

	}

	for ( int32_t i = 0; i < t.previewed.count ( ); i++ )
		if ( t.previewed [ i ].place == place && t.previewed [ i ].emission == t.emit )
			return expressions_previewed ( t, i );

	int32_t capture_default = 0;
	int32_t this_capture = 0;
	int32_t this_place = -1;
	stock::list < int32_t > explicit_captures;
	int32_t close = read_close_of ( t, t.at );

	t.at++;

	while ( t.at < close ) {

		if ( read_mark ( t, "&" ) && ( read_mark ( t, ",", 1 ) || t.at + 1 == close ) ) {

			capture_default = 1;
			t.at++;

		} else if ( read_mark ( t, "=" ) ) {

			capture_default = 2;
			t.at++;

		} else if ( read_is ( t, KEYWORD_THIS ) || ( read_mark ( t, "*" ) && read_is ( t, KEYWORD_THIS, 1 ) ) ) {

			this_capture = read_mark ( t, "*" ) ? 2 : 1;
			this_place = t.at;
			t.at += this_capture;

		} else {

			bool by_reference = read_take_mark ( t, "&" );
			int32_t name_place = t.at;
			int32_t name = read_name ( t );

			if ( name < 0 ) {

				t.at = close;

				break;

			}

			int32_t found = scopes_find ( t, t.current, name );

			if ( found < 0 || t.symbols [ found ].kind != symbol_kind::VARIABLE ) {

				read_problem ( t, name_place, "a lambda captures only local variables" );

			} else {

				explicit_captures.push ( t.symbols [ found ].entity );
				explicit_captures.push ( by_reference ? 1 : 0 );
				explicit_captures.push ( name_place );

			}

		}

		if ( !read_take_mark ( t, "," ) )
			break;

	}

	t.at = close + 1;

	int32_t record_index = declarations_lambda_record ( t );
	declarator named;
	stock::list < int32_t > parameters;
	bool variadic = false;
	int32_t parameters_at = t.at;

	if ( read_mark ( t, "(" ) )
		declarations_parameters ( t, named, parameters, variadic );

	int32_t result = 0;
	bool changes = false;

	for ( ;; ) {

		if ( read_take ( t, KEYWORD_MUTABLE ) ) {

			changes = true;

			continue;

		}

		if ( read_take ( t, KEYWORD_CONSTEXPR ) )
			continue;

		if ( read_take ( t, KEYWORD_NOEXCEPT ) ) {

			if ( read_mark ( t, "(" ) )
				read_skip_balanced ( t );

			continue;

		}

		if ( read_attributes ( t ).flags != 0 )
			continue;

		break;

	}

	if ( read_take_mark ( t, "->" ) )
		result = declarations_type_id ( t );

	if ( !read_mark ( t, "{" ) ) {

		read_expect ( t, "{" );

		return expressions_bad ( );

	}

	bool generic = false;

	for ( int32_t i = 0; i < parameters.count ( ); i++ )
		generic = generic || closures_has_auto ( t, parameters [ i ] );

	if ( generic ) {

		bool needs_this = false;
		int32_t body = t.at;
		int32_t body_end = read_close_of ( t, t.at );

		closures_precapture ( t, body + 1, body_end, capture_default, explicit_captures, needs_this );

		if ( needs_this && this_capture == 0 && capture_default != 0 ) {

			int32_t outer_this = -1;
			int32_t outer_type = 0;

			if ( expressions_current_this ( t, place, outer_this, outer_type ) ) {

				this_capture = 1;
				this_place = place;

			}

		}

		t.at = body_end + 1;

		operand closure = expressions_closure ( t, record_index, -1, explicit_captures, this_capture, this_place, capture_default, place, parameters_at, body, result );

		t.generics [ t.records [ record_index ].generic ].changes = changes;

		return closure;

	}

	int32_t index = t.functions.count ( );
	function& made = t.functions.emplace ( );

	made.name = names_intern ( t.names, "operator()" );
	made.scope = t.records [ record_index ].members;
	made.context = t.current;
	made.record = record_index;
	made.type = types_function ( t.types, result != 0 ? result : types_auto ( t.types ), parameters.data ( ), parameters.count ( ), false );
	made.flags = FUNCTION_LAMBDA | FUNCTION_INLINE | FUNCTION_DEFINED | ( changes ? 0u : FUNCTION_CONST ) | ( linkage_internal_record ( t, record_index ) ? FUNCTION_INTERNAL : 0u );
	made.body_first = t.at;
	made.parameter_names = named.parameter_names;
	made.defaults_first = named.defaults_first;
	made.defaults_end = named.defaults_end;
	made.place = place;
	t.records [ record_index ].call_operator = index;

	int32_t declared = scopes_declare ( t, t.records [ record_index ].members, made.name, symbol_kind::FUNCTION );

	t.symbols [ declared ].entity = index;
	t.symbols [ declared ].type = t.functions [ index ].type;

	return expressions_closure ( t, record_index, index, explicit_captures, this_capture, this_place, capture_default, place, parameters_at, -1, result );

}

code::operand code::expressions_closure ( translation& t, int32_t record_index, int32_t function_index, const stock::list < int32_t >& explicit_captures, int32_t this_capture, int32_t this_place, int32_t capture_default, int32_t place, int32_t parameters_at, int32_t body, int32_t result ) {

	stock::list < int32_t > captures;

	if ( this_capture != 0 ) {

		int32_t outer_this = -1;
		int32_t outer_type = 0;

		if ( !expressions_current_this ( t, this_place, outer_this, outer_type ) ) {

			read_problem ( t, this_place, "this can only be captured inside a member function" );

		} else {

			int32_t field_type = this_capture == 2 ? types_unqualified ( t.types, types_at ( t.types, outer_type ).base ) : outer_type;

			captures.push ( -1 );
			captures.push ( expressions_closure_field ( t, record_index, names_intern ( t.names, "(this)" ), field_type, this_place ) );
			captures.push ( this_capture );

		}

	}

	for ( int32_t i = 0; i < explicit_captures.count ( ); i += 3 ) {

		const variable& outer = t.variables [ explicit_captures [ i ] ];
		bool by_reference = expressions_captures_address ( t, outer, explicit_captures [ i + 1 ] != 0, explicit_captures [ i + 2 ] );
		int32_t referred = types_referred ( t.types, outer.type );
		int32_t field_type = by_reference ? types_pointer ( t.types, referred ) : types_unqualified ( t.types, referred );
		int32_t field_index = expressions_closure_field ( t, record_index, outer.name, field_type, explicit_captures [ i + 2 ] );

		captures.push ( explicit_captures [ i ] );
		captures.push ( field_index );
		captures.push ( by_reference ? 1 : 0 );

	}

	if ( function_index >= 0 ) {

		statements_lambda ( t, function_index, record_index, captures, capture_default );

	} else {

		int32_t generic = t.generics.count ( );
		generic_lambda& made = t.generics.emplace ( );

		made.record = record_index;
		made.parameters = parameters_at;
		made.body = body;
		made.context = t.current;
		made.result = result;
		made.place = place;
		made.captures = captures;
		t.records [ record_index ].generic = generic;

	}

	t.records [ record_index ].defining = false;
	t.records [ record_index ].complete = true;

	t.records [ record_index ].size = ( t.records [ record_index ].size + t.records [ record_index ].align - 1 ) / t.records [ record_index ].align * t.records [ record_index ].align;
	t.records [ record_index ].nv_size = t.records [ record_index ].size;
	t.records [ record_index ].nv_align = t.records [ record_index ].align;

	if ( t.records [ record_index ].size == 0 ) {

		t.records [ record_index ].size = 1;
		t.records [ record_index ].leads_zero = true;
		t.records [ record_index ].ends_zero = true;

	}

	if ( t.previewing ) {

		previewed_lambda& seen = t.previewed.emplace ( );

		seen.place = place;
		seen.end = t.at;
		seen.emission = t.emit;
		seen.record = record_index;
		seen.captures = captures;

	}

	return expressions_captured ( t, record_index, captures, place );

}

code::operand code::expressions_previewed ( translation& t, int32_t index ) {

	const previewed_lambda seen = t.previewed [ index ];

	t.previewed.remove ( index );
	t.at = seen.end;

	if ( t.previewing )
		t.previewed.push ( seen );

	return expressions_captured ( t, seen.record, seen.captures, seen.place );

}

int32_t code::expressions_capture ( translation& t, int32_t emission_index, int32_t outer_index, int32_t field_index, bool by_reference, int32_t place ) {

	const variable outer = t.variables [ outer_index ];
	int32_t referred = types_referred ( t.types, outer.type );
	bool fixed = ( t.functions [ t.emissions [ emission_index ].function ].flags & FUNCTION_CONST ) != 0;
	int32_t index = t.variables.count ( );
	variable& made = t.variables.emplace ( );

	made.name = outer.name;
	made.type = by_reference ? types_reference ( t.types, referred ) : types_qualified ( t.types, referred, fixed ? TYPES_CONST : 0 );
	made.declared = outer.declared != 0 ? outer.declared : outer.type;
	made.storage = storage_kind::CAPTURE;
	made.emission = emission_index;
	made.reference = by_reference;
	made.number = t.fields [ field_index ].offset;
	made.place = place;

	int32_t declared = scopes_declare ( t, t.emissions [ emission_index ].closure_scope, outer.name, symbol_kind::VARIABLE );

	t.symbols [ declared ].entity = index;
	t.symbols [ declared ].type = t.variables [ index ].type;

	return index;

}

bool code::expressions_captures_address ( translation& t, const variable& outer, bool asked, int32_t place ) {

	if ( asked && outer.bits.count > 0 )
		read_problem ( t, place, "a bit-field cannot be captured by reference" );

	return asked || types_kind ( t.types, types_referred ( t.types, outer.type ) ) == type_kind::FUNCTION;

}

code::operand code::expressions_captured ( translation& t, int32_t record_index, const stock::list < int32_t >& captures, int32_t place ) {

	operand closure = expressions_temporary ( t, t.records [ record_index ].type, place );

	for ( int32_t i = 0; i < captures.count ( ); i += 3 ) {

		if ( captures [ i ] < 0 ) {

			int32_t outer_this = -1;
			int32_t outer_type = 0;
			const field slot = t.fields [ captures [ i + 1 ] ];
			int32_t address = lower_offset ( t, closure.value, slot.offset );

			if ( !expressions_current_this ( t, place, outer_this, outer_type ) )
				continue;

			if ( captures [ i + 2 ] == 2 ) {

				operand object;

				object.kind = operand_kind::ADDRESS;
				object.lvalue = true;
				object.type = slot.type;
				object.value = outer_this;
				initialize_copy ( t, address, object, slot.type, place );

			} else {

				lower_store ( t, address, outer_this );

			}

			continue;

		}

		operand outer = expressions_variable ( t, captures [ i ], place );
		const field& slot = t.fields [ captures [ i + 1 ] ];
		int32_t address = lower_offset ( t, closure.value, slot.offset );

		if ( expressions_is_bad ( outer ) )
			continue;

		if ( captures [ i + 2 ] )
			lower_store ( t, address, outer.value );
		else if ( types_is_record ( t.types, slot.type ) || types_kind ( t.types, slot.type ) == type_kind::ARRAY )
			initialize_copy ( t, address, outer, slot.type, place );
		else
			expressions_store ( t, address, slot.type, { }, outer, place );

	}

	return closure;

}