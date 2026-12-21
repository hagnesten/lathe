#include "code/compile/front/statements/jumps/jumps.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

void code::statements_leave ( translation& t, int32_t value, int32_t mark, int32_t skip, int32_t place ) {

	cleanup_flush ( t, mark, place );

	if ( t.emit >= 0 && lower_open ( t ) ) {

		stock::list < cleanup_entry > live = t.emissions [ t.emit ].cleanups;

		for ( int32_t i = live.count ( ) - 1; i >= 0; i-- )
			if ( live [ i ].address != skip )
				cleanup_destroy_as ( t, live [ i ].address, live [ i ].type, live [ i ].part, place );

	}

	lower_return ( t, value );

}

int32_t code::statements_shared_depth ( const stock::list < cleanup_entry >& a, const stock::list < cleanup_entry >& b ) {

	int32_t depth = 0;

	while ( depth < a.count ( ) && depth < b.count ( ) && a [ depth ].address == b [ depth ].address )
		depth++;

	return depth;

}

void code::statements_goto ( translation& t, int32_t name, int32_t place ) {

	int32_t block = statements_label ( t, name, place, false );

	if ( t.emit < 0 || block < 0 )
		return;

	for ( const label_entry& one : t.emissions [ t.emit ].labels ) {

		if ( one.name != name || !one.defined )
			continue;

		stock::list < cleanup_entry > live = t.emissions [ t.emit ].cleanups;

		cleanup_unwind_list ( t, live, statements_shared_depth ( live, one.live ), place );
		lower_jump ( t, block );

		return;

	}

	if ( t.emissions [ t.emit ].cleanups.empty ( ) ) {

		lower_jump ( t, block );

		return;

	}

	int32_t trampoline = lower_block ( t );
	pending_goto made;

	made.name = name;
	made.block = trampoline;
	made.live = t.emissions [ t.emit ].cleanups;
	t.emissions [ t.emit ].gotos.push ( made );
	lower_jump ( t, trampoline );

}

int32_t code::statements_label ( translation& t, int32_t name, int32_t place, bool defining ) {

	if ( t.emit < 0 )
		return -1;

	for ( int32_t i = 0; i < t.emissions [ t.emit ].labels.count ( ); i++ ) {

		label_entry& one = t.emissions [ t.emit ].labels [ i ];

		if ( one.name != name )
			continue;

		if ( defining && one.defined ) {

			stock::writer message;

			message.add ( "label " ).add ( names_letters ( t.names, name ) ).add ( " is defined twice" );
			read_problem ( t, place, message );

		}

		if ( defining )
			t.emissions [ t.emit ].labels [ i ].defined = true;

		return t.emissions [ t.emit ].labels [ i ].block;

	}

	int32_t block = lower_block ( t );
	label_entry& made = t.emissions [ t.emit ].labels.emplace ( );

	made.name = name;
	made.block = block;
	made.place = place;
	made.defined = defining;

	return block;

}

void code::statements_return ( translation& t ) {

	int32_t place = t.at;

	t.at++;

	if ( t.emit < 0 ) {

		read_skip_statement ( t );

		return;

	}

	int32_t index = t.emit;
	int32_t mark = cleanup_mark ( t );

	if ( read_take_mark ( t, ";" ) ) {

		if ( t.emissions [ index ].deduce_result ) {

			t.emissions [ index ].deduce_result = false;
			t.emissions [ index ].result_type = types_builtin ( type_kind::VOID );

		}

		if ( types_kind ( t.types, t.emissions [ index ].result_type ) != type_kind::VOID )
			read_problem ( t, place, "this function must return a value" );

		statements_leave ( t, -1, mark, -1, place );

		return;

	}

	operand value;

	place = t.at;

	if ( read_mark ( t, "{" ) ) {

		if ( t.emissions [ index ].deduce_result || !types_is_record ( t.types, t.emissions [ index ].result_type ) ) {

			read_problem ( t, place, "return { } needs a class result" );
			read_skip_statement ( t );

			return;

		}

		value = expressions_temporary ( t, t.emissions [ index ].result_type, place );

		init_place at;

		at.address = value.value;
		initialize_braced ( t, at, value.type, place );

	} else {

		value = expressions_parse ( t );

	}

	read_expect ( t, ";" );

	if ( expressions_is_bad ( value ) )
		return;

	emission& here = t.emissions [ index ];

	if ( here.deduce_result ) {

		if ( types_is_record ( t.types, value.type ) ) {

			read_problem ( t, place, "a lambda that returns a class needs -> type" );

			return;

		}

		operand plain = convert_value ( t, value );

		here.deduce_result = false;
		here.result_type = types_unqualified ( t.types, plain.type );
		t.module.functions [ here.ir ].result = calls_result_type ( t, here.result_type, true );

		const type_entry type = types_at ( t.types, t.functions [ here.function ].type );
		stock::list < int32_t > parameters;

		parameters.add ( t.types.lists.data ( ) + type.first, type.count );
		t.functions [ here.function ].type = types_function ( t.types, here.result_type, parameters.data ( ), parameters.count ( ), false );

	}

	int32_t result = t.emissions [ index ].result_type;

	if ( types_kind ( t.types, result ) == type_kind::VOID ) {

		if ( types_kind ( t.types, value.type ) != type_kind::VOID )
			read_problem ( t, place, "a void function cannot return a value" );

		statements_leave ( t, -1, mark, -1, place );

		return;

	}

	if ( types_is_reference ( t.types, result ) ) {

		if ( value.kind != operand_kind::ADDRESS || !convert_same_unqualified ( t, value.type, types_referred ( t.types, result ) ) ) {

			read_problem ( t, place, "this function returns a reference and needs a value with an address" );

			return;

		}

		statements_leave ( t, value.value, mark, -1, place );

		return;

	}

	if ( types_is_record ( t.types, result ) ) {

		if ( !convert_same_unqualified ( t, value.type, result ) && initialize_constructors ( t, result ) >= 0 ) {

			operand made = expressions_temporary ( t, types_unqualified ( t.types, result ), place );
			stock::list < operand > arguments;

			arguments.push ( value );

			if ( expressions_is_bad ( made ) || !initialize_construct ( t, made.value, made.type, arguments, true, place ) )
				return;

			value = made;

		}

		if ( !convert_same_unqualified ( t, value.type, result ) ) {

			stock::writer message;

			message.add ( "cannot return " );
			scopes_write_type ( t, value.type, message );
			message.add ( " from a function that returns " );
			scopes_write_type ( t, result, message );
			read_problem ( t, place, message );

			return;

		}

		operand source = convert_address ( t, value );
		ir_function* into = lower_function ( t );
		bool local = into && source.value >= 0 && ( into->values [ source.value ].op == ir_op::SLOT || into->values [ source.value ].op == ir_op::PARAMETER );

		cleanup_release ( t, source.value );

		if ( t.emissions [ index ].memory_result ) {

			if ( value.lvalue && !local ) {

				initialize_copy ( t, t.emissions [ index ].sret, value, result, place );
				statements_leave ( t, t.emissions [ index ].sret, mark, -1, place );

				return;

			}

			lower_copy ( t, t.emissions [ index ].sret, source.value, scopes_size ( t, result ) );
			statements_leave ( t, t.emissions [ index ].sret, mark, source.value, place );

			return;

		}

		statements_leave ( t, lower_load ( t, calls_abi_type ( t, result ), source.value ), mark, source.value, place );

		return;

	}

	operand converted = convert_to ( t, value, result, place, false );

	if ( !expressions_is_bad ( converted ) )
		statements_leave ( t, convert_materialize ( t, converted ), mark, -1, place );

}