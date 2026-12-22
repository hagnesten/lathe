#include "code/compile/front/closures/closures.h"
#include "code/compile/front/concepts/concepts.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/deduction/deduction.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/statements/bodies/bodies.h"

bool code::closures_has_auto ( translation& t, int32_t type ) {

	for ( int32_t step = 0; step < 64 && type > 0; step++ ) {

		const type_entry one = types_at ( t.types, type );

		if ( one.kind == type_kind::AUTO )
			return true;

		if ( one.kind != type_kind::POINTER && one.kind != type_kind::MEMBER && one.kind != type_kind::REFERENCE && one.kind != type_kind::RVALUE && one.kind != type_kind::ARRAY )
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

		case type_kind::MEMBER:

			return types_qualified ( t.types, types_member ( t.types, one.entity, closures_replace_auto ( t, one.base, replacement ) ), one.qualifiers );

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

bool code::closures_is_exact ( const translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	return one.kind == type_kind::AUTO && one.entity == TYPES_AUTO_EXACT;

}

int32_t code::closures_deduce ( translation& t, int32_t pattern, const operand& value ) {

	stock::list < template_argument > bound;
	stock::list < uint8_t > known;

	bound.resize ( 1 );
	known.fill ( 1, 0 );

	if ( !deduction_argument ( t, closures_replace_auto ( t, pattern, types_param ( t.types, 0, false ) ), value, bound, known ) || !known [ 0 ] )
		return 0;

	closures_constrain ( t, pattern, bound [ 0 ].type );

	return closures_replace_auto ( t, pattern, bound [ 0 ].type );

}

void code::closures_constrain ( translation& t, int32_t pattern, int32_t type ) {

	int32_t walk = pattern;

	while ( types_kind ( t.types, walk ) != type_kind::AUTO )
		walk = types_at ( t.types, walk ).base;

	int32_t place = static_cast < int32_t > ( types_at ( t.types, walk ).length );
	int32_t at = t.at;

	if ( place == 0 )
		return;

	t.at = place;

	bool holds = concepts_type_holds ( t, type );

	t.at = at;

	if ( holds )
		return;

	stock::writer message;

	message.add ( "this value is " );
	scopes_write_type ( t, type, message );
	message.add ( ", which does not meet " ).add ( t.tokens [ place ].letters, t.tokens [ place ].size );
	read_problem ( t, place, message );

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
	made.flags = FUNCTION_LAMBDA | FUNCTION_INLINE | FUNCTION_DEFINED | ( shape.changes ? 0u : FUNCTION_CONST ) | ( linkage_internal_record ( t, shape.record ) || linkage_internal_type ( t, type ) ? FUNCTION_INTERNAL : 0u );
	made.body_first = shape.body;
	made.parameter_names = names;
	made.place = shape.place;
	t.generics [ generic ].keys.push ( type );
	t.generics [ generic ].instances.push ( index );

	stock::list < int32_t > captures = shape.captures;
	replay_state before;

	templates_save ( t, before );
	t.current = shape.context;
	t.pattern = false;
	statements_lambda ( t, index, shape.record, captures, 0 );
	templates_restore ( t, before );

	return index;

}

void code::closures_pointer ( translation& t, int32_t record_index, int32_t pointer ) {

	const record holder = t.records [ record_index ];

	if ( !holder.fields.empty ( ) || !types_is_pointer ( t.types, pointer ) || types_kind ( t.types, types_at ( t.types, pointer ).base ) != type_kind::FUNCTION )
		return;

	int32_t target = holder.call_operator;

	if ( holder.generic >= 0 ) {

		stock::list < operand > arguments;

		calls_parameters ( t, types_at ( t.types, pointer ).base, arguments );
		target = closures_pick ( t, holder.generic, arguments, holder.place );

	}

	for ( int32_t known : holder.conversions )
		if ( target < 0 || t.functions [ t.functions [ known ].target ].target == target )
			return;

	if ( target < 0 )
		return;

	int32_t entry = t.functions.count ( );
	function& called = t.functions.emplace ( );

	called.name = names_intern ( t.names, "(lambda)" );
	called.scope = ENTITIES_GLOBAL_SCOPE;
	called.context = ENTITIES_GLOBAL_SCOPE;
	called.type = t.functions [ target ].type;
	called.flags = FUNCTION_INTERNAL;
	called.place = holder.place;
	called.made = function_made::CLOSURE_ENTRY;
	called.target = target;

	int32_t conversion = t.functions.count ( );
	function& made = t.functions.emplace ( );

	made.name = names_intern ( t.names, "(lambda pointer)" );
	made.scope = holder.members;
	made.context = holder.members;
	made.record = record_index;
	made.type = types_function ( t.types, types_pointer ( t.types, t.functions [ target ].type ), nullptr, 0, false );
	made.flags = FUNCTION_CONVERSION | FUNCTION_CONST | FUNCTION_INTERNAL;
	made.place = holder.place;
	made.made = function_made::CLOSURE_POINTER;
	made.target = entry;
	t.records [ record_index ].conversions.push ( conversion );

}

void code::closures_emit_entry ( translation& t, int32_t function_index ) {

	replay_state before;
	int32_t previous = t.emit;

	templates_save ( t, before );
	t.discard = false;
	t.pattern = false;
	t.functions [ function_index ].emitted = true;
	statements_begin ( t, function_index, -1 );

	int32_t target = t.functions [ function_index ].target;
	int32_t result = t.emissions [ t.emit ].result_type;
	int32_t ir = t.emissions [ t.emit ].ir;
	bool memory = t.emissions [ t.emit ].memory_result;
	bool copied = !memory && calls_memory_result ( t, result, true );
	int32_t count = t.module.functions [ ir ].parameters.count ( );
	int32_t held = copied ? lower_slot ( t, scopes_size ( t, result ), scopes_align ( t, result ) ) : -1;
	stock::list < int32_t > values;

	values.push ( lower_constant ( t, ir_type::I64, 0 ) );

	if ( copied )
		values.push ( held );

	for ( int32_t i = 0; i < count; i++ )
		values.push ( ir_parameter ( t.module.functions [ ir ], i ) );

	ir_type returned = calls_result_type ( t, result, true );
	int32_t called = lower_call ( t, returned, -1, calls_symbol ( t, target ), values.data ( ), values.count ( ) );

	if ( copied )
		called = lower_load ( t, calls_abi_type ( t, result ), held );

	lower_return ( t, returned == ir_type::NONE ? -1 : called );
	statements_end ( t );
	t.emit = previous;
	templates_restore ( t, before );

}

code::operand code::closures_call ( translation& t, const operand& closure, stock::list < operand >& arguments, int32_t place ) {

	int32_t record_index = types_at ( t.types, types_unqualified ( t.types, closure.type ) ).entity;
	int32_t instance = closures_pick ( t, t.records [ record_index ].generic, arguments, place );

	if ( instance < 0 )
		return expressions_bad ( );

	operand object = convert_address ( t, closure );

	return calls_function ( t, instance, object.value, types_unqualified ( t.types, closure.type ), arguments, place );

}

int32_t code::closures_pick ( translation& t, int32_t generic, const stock::list < operand >& arguments, int32_t place ) {

	replay_state before;
	declarator named;
	stock::list < int32_t > types;
	bool variadic = false;

	templates_save ( t, before );
	t.current = t.generics [ generic ].context;
	t.at = t.generics [ generic ].parameters;
	t.pattern = false;
	declarations_parameters ( t, named, types, variadic );
	templates_restore ( t, before );

	if ( arguments.count ( ) > types.count ( ) ) {

		stock::writer message;

		message.add ( "this lambda takes " ).number ( types.count ( ) ).add ( " arguments but " ).number ( arguments.count ( ) ).add ( " were given" );
		read_problem ( t, place, message );

		return -1;

	}

	stock::list < int32_t > concrete;

	for ( int32_t i = 0; i < types.count ( ); i++ ) {

		if ( !closures_has_auto ( t, types [ i ] ) ) {

			concrete.push ( types [ i ] );

			continue;

		}

		int32_t deduced = i < arguments.count ( ) ? closures_deduce ( t, types [ i ], arguments [ i ] ) : 0;

		if ( deduced == 0 ) {

			stock::writer message;

			message.add ( "the type of this lambda's parameter " ).number ( i + 1 ).add ( " cannot be deduced from the call" );
			read_problem ( t, place, message );

			return -1;

		}

		concrete.push ( declarations_parameter_type ( t, deduced ) );

	}

	return closures_instance ( t, generic, concrete, named.parameter_names, place );

}