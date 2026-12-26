#include "code/compile/front/immediate/immediate.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/constants/constants.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"

bool code::immediate_reads_variable ( const translation& t, int32_t value ) {

	const emission& here = t.emissions [ t.emit ];
	const ir_function& into = t.module.functions [ here.ir ];

	if ( value < 0 )
		return false;

	const ir_instruction& one = into.values [ value ];

	if ( one.op == ir_op::SLOT ) {

		for ( const variable& named : t.variables )
			if ( named.emission == t.emit && named.address == value && named.storage != storage_kind::GLOBAL && !named.known && !named.reference )
				return true;

		return false;

	}

	bool passes = one.op == ir_op::LOAD || ( one.op >= ir_op::ADD && one.op <= ir_op::BITS );

	return passes && ( immediate_reads_variable ( t, one.a ) || immediate_reads_variable ( t, one.b ) );

}

bool code::immediate_refused ( translation& t, int32_t function_index, const stock::list < operand >& arguments, int32_t place ) {

	if ( ( t.functions [ function_index ].flags & FUNCTION_CONSTEVAL ) == 0 || t.discard || t.emit < 0 || t.emissions [ t.emit ].trial || t.compiling_only || !lower_live ( t ) )
		return false;

	const function& around = t.functions [ t.emissions [ t.emit ].function ];

	if ( ( around.flags & ( FUNCTION_CONSTEVAL | FUNCTION_DEFAULTED ) ) || around.template_index >= 0 || ( around.record >= 0 && ( t.records [ around.record ].is_lambda || t.records [ around.record ].template_index >= 0 ) ) )
		return false;

	const type_entry shape = types_at ( t.types, t.functions [ function_index ].type );

	for ( int32_t i = 0; i < arguments.count ( ) && i < shape.count; i++ ) {

		const operand& one = arguments [ i ];
		bool scalar = types_is_arithmetic ( t.types, types_unqualified ( t.types, one.type ) ) && !types_is_reference ( t.types, t.types.lists [ shape.first + i ] );

		if ( !scalar || ( one.kind != operand_kind::VALUE && ( one.kind != operand_kind::ADDRESS || one.global >= 0 ) ) || !immediate_reads_variable ( t, one.value ) )
			continue;

		stock::writer message;

		message.add ( names_letters ( t.names, t.functions [ function_index ].name ) ).add ( " is consteval, but argument " ).number ( i + 1 ).add ( " is only known at run time" );
		read_problem ( t, place, message );

		return true;

	}

	return false;

}

bool code::immediate_closure ( const translation& t, int32_t function_index ) {

	int32_t record_index = t.functions [ function_index ].record;

	return record_index >= 0 && t.records [ record_index ].is_lambda && scopes_empty ( t, record_index );

}

bool code::immediate_applies ( const translation& t, int32_t function_index, const stock::list < operand >& arguments ) {

	uint32_t flags = t.functions [ function_index ].flags;

	if ( ( flags & FUNCTION_CONSTEVAL ) == 0 || t.discard || t.emit < 0 || t.emissions [ t.emit ].trial )
		return false;

	if ( t.functions [ t.emissions [ t.emit ].function ].flags & FUNCTION_CONSTEVAL )
		return false;

	if ( calls_is_member ( t, function_index ) && ( flags & FUNCTION_CONSTRUCTOR ) == 0 && !immediate_closure ( t, function_index ) )
		return false;

	for ( const operand& one : arguments )
		if ( one.kind != operand_kind::CONSTANT && ( one.kind != operand_kind::ADDRESS || one.global < 0 ) )
			return false;

	return true;

}

void code::immediate_write ( translation& t, int32_t address, const ir_symbol& value ) {

	const ir_type widths [ 4 ] = { ir_type::I8, ir_type::I16, ir_type::I32, ir_type::I64 };

	for ( int64_t at = 0; at < value.size; ) {

		int32_t width = 3;
		int64_t bits = 0;
		int32_t made = -1;

		while ( at + ( 1 << width ) > value.size )
			width--;

		stock::bytes_copy ( &bits, value.bytes.data ( ) + at, 1 << width );

		for ( const ir_relocation& one : value.relocations )
			if ( one.offset == at )
				made = lower_offset ( t, lower_symbol ( t, one.symbol ), one.addend );

		lower_store ( t, lower_offset ( t, address, at ), made < 0 ? lower_constant ( t, widths [ width ], bits ) : made );
		at += 1 << width;

	}

}

code::operand code::immediate_call ( translation& t, int32_t function_index, int32_t object, int32_t object_type, stock::list < operand >& arguments, int32_t place ) {

	bool constructor = ( t.functions [ function_index ].flags & FUNCTION_CONSTRUCTOR ) != 0;
	constant_trial trial;
	ir_symbol made;

	constants_open ( t, place, trial );

	for ( operand& one : arguments )
		if ( one.kind == operand_kind::ADDRESS )
			one.value = lower_offset ( t, lower_symbol ( t, one.global ), one.number );

	operand value = calls_function ( t, function_index, constructor ? trial.address : calls_is_member ( t, function_index ) ? lower_slot ( t, 1, 1 ) : -1, object_type, arguments, place );
	int32_t type = constructor ? object_type : value.type;
	bool nothing = types_kind ( t.types, type ) == type_kind::VOID;

	made.size = nothing ? 0 : scopes_size ( t, type );

	if ( !constructor && !nothing && !expressions_is_bad ( value ) ) {

		init_place at;

		at.address = trial.address;
		initialize_from ( t, at, type, value, place );

	}

	t.emissions [ t.emit ].cleanups.clear ( );

	if ( !constants_close ( t, trial, -1, made ) ) {

		stock::writer message;

		message.add ( "this call has to be worked out while compiling, but it " ).add ( t.evaluated_why );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	if ( nothing )
		return value;

	operand kept;

	if ( constructor ) {

		kept.kind = operand_kind::ADDRESS;
		kept.type = object_type;
		kept.value = object;
		kept.place = place;

	} else {

		kept = expressions_temporary ( t, type, place );
		cleanup_temporary ( t, kept.value, kept.type );

	}

	immediate_write ( t, kept.value, made );

	return kept;

}