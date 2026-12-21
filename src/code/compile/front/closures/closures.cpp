#include "code/compile/front/closures/closures.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/statements/bodies/bodies.h"

bool code::closures_has_auto ( translation& t, int32_t type ) {

	for ( int32_t step = 0; step < 64 && type > 0; step++ ) {

		const type_entry& one = types_at ( t.types, type );

		if ( one.kind == type_kind::AUTO )
			return true;

		if ( one.kind != type_kind::POINTER && one.kind != type_kind::REFERENCE && one.kind != type_kind::RVALUE && one.kind != type_kind::ARRAY )
			return false;

		type = one.base;

	}

	return false;

}

int32_t code::closures_replace_auto ( translation& t, int32_t type, int32_t replacement ) {

	const type_entry one = types_at ( t.types, type );

	switch ( one.kind ) {

		case type_kind::AUTO:

			if ( types_is_reference ( t.types, replacement ) )
				return replacement;

			return one.qualifiers != 0 ? types_qualified ( t.types, replacement, one.qualifiers ) : replacement;

		case type_kind::POINTER:

			return types_qualified ( t.types, types_pointer ( t.types, closures_replace_auto ( t, one.base, replacement ) ), one.qualifiers );

		case type_kind::REFERENCE: {

			int32_t inner = closures_replace_auto ( t, one.base, replacement );

			return types_is_reference ( t.types, inner ) ? types_reference ( t.types, types_referred ( t.types, inner ) ) : types_reference ( t.types, inner );

		}

		case type_kind::RVALUE: {

			int32_t inner = closures_replace_auto ( t, one.base, replacement );

			return types_is_reference ( t.types, inner ) ? inner : types_rvalue ( t.types, inner );

		}

		case type_kind::ARRAY:

			return types_array ( t.types, closures_replace_auto ( t, one.base, replacement ), one.length );

		default:

			return type;

	}

}

void code::closures_precapture ( translation& t, int32_t first, int32_t end, int32_t capture_default, stock::list < int32_t >& explicit_captures, bool& needs_this ) {

	for ( int32_t i = first; i < end; i++ ) {

		const piece& one = t.tokens [ i ];

		if ( one.kind != token_kind::NAME || ( i > first && ( piece_mark ( t.tokens [ i - 1 ], "." ) || piece_mark ( t.tokens [ i - 1 ], "->" ) || piece_mark ( t.tokens [ i - 1 ], "::" ) ) ) )
			continue;

		if ( one.name == KEYWORD_THIS ) {

			needs_this = true;

			continue;

		}

		if ( one.name < KEYWORD_FINAL )
			continue;

		int32_t found = scopes_find ( t, t.current, one.name );

		if ( found < 0 )
			continue;

		const symbol named = t.symbols [ found ];

		if ( ( named.kind == symbol_kind::FIELD || named.kind == symbol_kind::FUNCTION ) && named.scope >= 0 && t.scopes [ named.scope ].kind == scope_kind::RECORD ) {

			needs_this = true;

			continue;

		}

		if ( capture_default == 0 || named.kind != symbol_kind::VARIABLE )
			continue;

		const variable& outer = t.variables [ named.entity ];

		if ( outer.storage == storage_kind::GLOBAL || outer.emission != t.emit )
			continue;

		bool seen = false;

		for ( int32_t k = 0; k < explicit_captures.count ( ) && !seen; k += 3 )
			seen = explicit_captures [ k ] == named.entity;

		if ( seen )
			continue;

		explicit_captures.push ( named.entity );
		explicit_captures.push ( capture_default == 1 ? 1 : 0 );
		explicit_captures.push ( i );

	}

}

int32_t code::closures_instance ( translation& t, int32_t generic, const stock::list < int32_t >& types, const stock::list < int32_t >& names, int32_t place ) {

	const generic_lambda shape = t.generics [ generic ];
	int32_t type = types_function ( t.types, shape.result != 0 ? shape.result : types_auto ( t.types ), types.data ( ), types.count ( ), false );

	for ( int32_t i = 0; i < shape.keys.count ( ); i++ )
		if ( shape.keys [ i ] == type )
			return shape.instances [ i ];

	int32_t index = t.functions.count ( );
	function& made = t.functions.emplace ( );

	made.name = names_intern ( t.names, "operator()" );
	made.scope = t.records [ shape.record ].members;
	made.context = shape.context;
	made.record = shape.record;
	made.type = type;
	made.flags = FUNCTION_LAMBDA | FUNCTION_CONST | FUNCTION_INTERNAL | FUNCTION_DEFINED;
	made.body_first = shape.body;
	made.parameter_names = names;
	made.place = shape.place;
	t.generics [ generic ].keys.push ( type );
	t.generics [ generic ].instances.push ( index );

	stock::list < int32_t > captures = shape.captures;
	stock::list < pack_index > packs;
	int32_t at = 0;
	int32_t current = 0;
	bool pattern = false;
	bool angle = false;
	int32_t split = -1;
	bool discard = false;

	templates_save ( t, packs, at, current, pattern, angle, split, discard );
	t.current = shape.context;
	t.pattern = false;
	statements_lambda ( t, index, shape.record, captures, 0 );
	templates_restore ( t, packs, at, current, pattern, angle, split, discard );

	return index;

}

code::operand code::closures_call ( translation& t, const operand& closure, stock::list < operand >& arguments, int32_t place ) {

	int32_t record_index = types_at ( t.types, types_unqualified ( t.types, closure.type ) ).entity;
	int32_t generic = t.records [ record_index ].generic;
	stock::list < pack_index > packs;
	int32_t at = 0;
	int32_t current = 0;
	bool pattern = false;
	bool angle = false;
	int32_t split = -1;
	bool discard = false;
	declarator named;
	stock::list < int32_t > types;
	bool variadic = false;

	templates_save ( t, packs, at, current, pattern, angle, split, discard );
	t.current = t.generics [ generic ].context;
	t.at = t.generics [ generic ].parameters;
	t.pattern = false;
	declarations_parameters ( t, named, types, variadic );
	templates_restore ( t, packs, at, current, pattern, angle, split, discard );

	if ( arguments.count ( ) > types.count ( ) ) {

		stock::writer message;

		message.add ( "this lambda takes " ).number ( types.count ( ) ).add ( " arguments but " ).number ( arguments.count ( ) ).add ( " were given" );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	stock::list < int32_t > concrete;

	for ( int32_t i = 0; i < types.count ( ); i++ ) {

		if ( !closures_has_auto ( t, types [ i ] ) ) {

			concrete.push ( types [ i ] );

			continue;

		}

		stock::list < template_argument > bound;
		stock::list < uint8_t > known;

		bound.resize ( 1 );
		known.fill ( 1, 0 );

		int32_t pattern_type = closures_replace_auto ( t, types [ i ], types_param ( t.types, 0, false ) );

		if ( i >= arguments.count ( ) || !templates_deduce_argument ( t, pattern_type, arguments [ i ], bound, known ) || !known [ 0 ] ) {

			stock::writer message;

			message.add ( "the type of this lambda's parameter " ).number ( i + 1 ).add ( " cannot be deduced from the call" );
			read_problem ( t, place, message );

			return expressions_bad ( );

		}

		concrete.push ( declarations_parameter_type ( t, closures_replace_auto ( t, types [ i ], bound [ 0 ].type ) ) );

	}

	int32_t instance = closures_instance ( t, generic, concrete, named.parameter_names, place );
	operand object = convert_address ( t, closure );

	return calls_function ( t, instance, object.value, types_unqualified ( t.types, closure.type ), arguments, place );

}