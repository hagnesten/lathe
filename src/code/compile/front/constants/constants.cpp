#include "code/compile/front/constants/constants.h"
#include "code/compile/front/long_doubles/long_doubles.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/statements/bodies/bodies.h"
#include "code/compile/front/expressions/conditional/conditional.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/translate/translate.h"
#include "code/compile/middle/optimize/optimize.h"
#include "stock/memory/bytes/bytes.h"

bool code::constants_prepare ( void* context, int32_t symbol ) {

	translation& t = *static_cast < translation* > ( context );

	if ( symbol >= t.symbol_functions.count ( ) || t.symbol_functions [ symbol ] < 0 )
		return t.module.symbols [ symbol ].function >= 0;

	int32_t function_index = t.symbol_functions [ symbol ];

	if ( t.functions [ function_index ].made == function_made::WRITTEN && ( t.functions [ function_index ].flags & FUNCTION_CONSTEXPR ) == 0 )
		return false;

	if ( !t.functions [ function_index ].emitted ) {

		if ( !calls_has_body ( t, function_index ) )
			return false;

		translate_function ( t, function_index );

	}

	return t.functions [ function_index ].finished;

}

bool code::constants_scalar ( translation& t, int32_t type ) {

	int32_t plain = types_unqualified ( t.types, type );

	return ( types_is_arithmetic ( t.types, plain ) || types_kind ( t.types, plain ) == type_kind::ENUM ) && lower_type ( t, plain ) != ir_type::I128;

}

bool code::constants_call ( translation& t, int32_t function_index, const stock::list < operand >& arguments, int32_t place, operand& out ) {

	const function one = t.functions [ function_index ];
	const type_entry type = types_at ( t.types, one.type );
	int32_t result = types_unqualified ( t.types, type.base );

	if ( ( one.flags & FUNCTION_CONSTEXPR ) == 0 || calls_is_member ( t, function_index ) || arguments.count ( ) != type.count || type.variadic || !constants_scalar ( t, result ) || t.stopped )
		return false;

	if ( one.emitted && !one.finished )
		return false;

	stock::list < evaluate_value > values;

	for ( int32_t i = 0; i < arguments.count ( ); i++ ) {

		int32_t parameter = t.types.lists [ type.first + i ];

		if ( arguments [ i ].kind != operand_kind::CONSTANT || arguments [ i ].global >= 0 || !constants_scalar ( t, parameter ) || !constants_scalar ( t, arguments [ i ].type ) )
			return false;

		int32_t failures = t.quiet_failures;

		t.quiet++;

		operand converted = convert_to ( t, arguments [ i ], parameter, place, false );

		t.quiet--;

		bool fine = t.quiet_failures == failures && converted.kind == operand_kind::CONSTANT;

		t.quiet_failures = failures;

		if ( !fine )
			return false;

		evaluate_value made;
		ir_type lowered = lower_type ( t, types_unqualified ( t.types, parameter ) );

		if ( ir_is_long_real ( lowered ) )
			longs_bits ( t, converted, made.bits, made.high );
		else
			made.bits = ir_is_float ( lowered ) ? optimize_bits ( lowered, converted.real ) : optimize_wrap ( lowered, converted.number );
		values.push ( made );

	}

	if ( !one.emitted ) {

		if ( one.body_first < 0 || one.made != function_made::WRITTEN )
			return false;

		statements_function ( t, function_index );

	}

	if ( !t.functions [ function_index ].finished )
		return false;

	evaluate_state state;
	evaluate_value made;

	state.module = &t.module;
	state.prepare = constants_prepare;
	state.context = &t;

	if ( !evaluate_call ( state, calls_symbol ( t, function_index ), values.data ( ), values.count ( ), made ) || !evaluate_settled ( state ) ) {

		t.evaluated_why = stock::text ( state.why.get ( ), state.why.size ( ) );

		return false;

	}

	ir_type lowered = lower_type ( t, result );
	bool quieted = lowered == ir_type::F32 && ( made.bits & 0x7FFFFFFF ) > 0x7F800000;

	if ( state.asked || quieted || made.region >= 0 || made.function >= 0 )
		return false;

	if ( ir_is_long_real ( lowered ) )
		out = longs_from_bits ( t, result, made.bits, made.high );
	else if ( ir_is_float ( lowered ) )
		out = convert_real ( result, optimize_real ( lowered, made.bits ) );
	else if ( types_kind ( t.types, result ) == type_kind::BOOL )
		out = convert_bool ( made.bits != 0 );
	else
		out = convert_constant ( result, convert_wrap ( t, made.bits, result ) );

	out.place = place;

	return true;

}

void code::constants_open ( translation& t, int32_t place, constant_trial& out ) {

	int32_t address = types_pointer ( t.types, types_builtin ( type_kind::VOID ) );
	int32_t type = types_function ( t.types, types_builtin ( type_kind::VOID ), &address, 1, false );
	int32_t name = names_intern ( t.names, "(constant)" );

	out.function = t.functions.count ( );
	out.previous = t.emit;
	out.current = t.current;
	out.discard = t.discard;

	function& made = t.functions.emplace ( );

	made.name = name;
	made.scope = ENTITIES_GLOBAL_SCOPE;
	made.context = t.current;
	made.type = type;
	made.flags = FUNCTION_INTERNAL;
	made.place = place;
	made.emitted = true;
	t.discard = false;
	statements_begin ( t, out.function, -1 );
	t.emissions [ t.emit ].trial = true;
	t.emissions [ t.emit ].within = out.previous;

	out.address = ir_parameter ( t.module.functions [ t.emissions [ t.emit ].ir ], 0 );

}

bool code::constants_close ( translation& t, const constant_trial& given, int32_t symbol, ir_symbol& out ) {

	int32_t ir = t.emissions [ t.emit ].ir;
	int32_t entry = t.functions [ given.function ].symbol;

	cleanup_flush ( t, 0, t.functions [ given.function ].place );
	statements_end ( t );
	t.emit = given.previous;
	t.current = given.current;
	t.discard = given.discard;

	evaluate_state state;
	evaluate_value address;
	evaluate_value unused;

	state.module = &t.module;
	state.prepare = constants_prepare;
	state.context = &t;
	address.region = evaluate_region_add ( state, out.size, true );

	if ( symbol >= 0 ) {

		state.symbol_regions.fill ( t.module.symbols.count ( ), -1 );
		state.symbol_regions [ symbol ] = address.region;

	}

	bool fine = evaluate_function ( state, ir, &address, 1, unused ) && evaluate_settled ( state ) && constants_keep ( state, address.region, out );

	if ( !fine )
		t.evaluated_why = stock::text ( state.why.get ( ), state.why.size ( ) );

	for ( int32_t i = 0; fine && i < out.relocations.count ( ); i++ ) {

		int32_t aimed = out.relocations [ i ].symbol;

		if ( aimed < t.symbol_functions.count ( ) && t.symbol_functions [ aimed ] >= 0 )
			calls_need ( t, t.symbol_functions [ aimed ], t.functions [ given.function ].place );

	}

	t.module.functions [ ir ] = ir_function ( );
	t.module.symbols [ entry ].defined = false;
	t.module.symbols [ entry ].function = -1;

	return fine;

}

bool code::constants_keep ( evaluate_state& from, int32_t region, ir_symbol& out ) {

	const evaluate_region& made = from.regions [ region ];

	out.bytes = made.bytes;
	out.relocations.clear ( );

	for ( int32_t i = 0; i < made.tag_offsets.count ( ); i++ ) {

		int32_t aimed = made.tag_regions [ i ];
		ir_relocation& moved = out.relocations.emplace ( );
		uint8_t* bytes = out.bytes.data ( ) + made.tag_offsets [ i ];

		moved.offset = made.tag_offsets [ i ];
		moved.symbol = aimed <= -2 ? -2 - aimed : from.symbol_regions.find ( aimed );

		if ( moved.symbol < 0 )
			return evaluate_fail ( from, "keeps the address of something that ends with the evaluation" );

		stock::bytes_copy ( &moved.addend, bytes, 8 );
		moved.addend -= from.module->symbols [ moved.symbol ].head;
		stock::bytes_zero ( bytes, 8 );

	}

	return true;

}

void code::constants_condition ( translation& t, int32_t start, bool commas, int32_t& known ) {

	constant_trial trial;
	ir_symbol made;
	int32_t value = -1;

	made.size = 1;
	t.at = start;
	constants_open ( t, start, trial );

	bool fine = convert_condition ( t, commas ? expressions_parse ( t ) : expressions_conditional ( t ), start, value, known );

	if ( fine && known < 0 )
		lower_store ( t, trial.address, lower_add ( t, ir_op::EXTEND_U, ir_type::I8, value ) );

	if ( constants_close ( t, trial, -1, made ) && fine && known < 0 )
		known = made.bytes [ 0 ];

}

bool code::constants_value ( translation& t, int32_t start, bool atom, operand& out ) {

	constant_trial trial;
	ir_symbol made;

	t.at = start;
	constants_open ( t, start, trial );

	operand value = convert_value ( t, atom ? expressions_binary ( t, CONSTANTS_ATOM_LEVEL ) : expressions_conditional ( t ) );

	bool scalar = types_is_scalar ( t.types, value.type );

	if ( scalar ) {

		made.size = scopes_size ( t, value.type );
		lower_store ( t, trial.address, convert_materialize ( t, value ) );

	}

	bool closed = constants_close ( t, trial, -1, made );

	if ( expressions_is_bad ( value ) )
		out = value;

	if ( !closed || !scalar || expressions_is_bad ( value ) )
		return false;

	int64_t bits [ 2 ] = { 0, 0 };

	stock::bytes_copy ( bits, made.bytes.data ( ), made.size );

	if ( made.size == 16 && bits [ 1 ] != ( bits [ 0 ] < 0 ? -1 : 0 ) ) {

		t.evaluated_why = stock::text ( "needs more than 64 bits" );

		return false;

	}

	out = convert_constant ( value.type, convert_wrap ( t, bits [ 0 ], value.type ) );
	out.place = start;

	return true;

}

bool code::constants_global ( translation& t, int32_t symbol, int32_t type, int32_t start, int32_t place ) {

	constant_trial trial;
	ir_symbol made;
	init_place at;

	t.at = start;
	constants_open ( t, place, trial );
	at.address = trial.address;
	made.size = scopes_size ( t, type );
	initialize_zero ( t, at, type, made.size );
	initialize_local ( t, at.address, type, place );
	t.emissions [ t.emit ].cleanups.clear ( );

	if ( !constants_close ( t, trial, symbol, made ) )
		return false;

	t.module.symbols [ symbol ].bytes = stock::move ( made.bytes );
	t.module.symbols [ symbol ].relocations = stock::move ( made.relocations );

	return true;

}