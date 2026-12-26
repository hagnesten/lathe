#include "code/compile/front/statements/jumps/jumps.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/aggregates/aggregates.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/coroutines/finding/finding.h"
#include "code/compile/front/expressions/type_of/type_of.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/overloads/overloads.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

void code::statements_leave ( translation& t, int32_t value, int32_t mark, int32_t skip, int32_t place ) {

	cleanup_flush ( t, mark, place );

	if ( t.emit >= 0 && lower_open ( t ) ) {

		const stock::list < cleanup_entry > live = t.emissions [ t.emit ].cleanups;

		cleanup_unwind_list ( t, live, 0, skip, place );

	}

	lower_return ( t, value );

}

int32_t code::statements_shared_depth ( const stock::list < cleanup_entry >& a, const stock::list < cleanup_entry >& b ) {

	int32_t depth = 0;

	while ( depth < a.count ( ) && depth < b.count ( ) && a [ depth ].address == b [ depth ].address )
		depth++;

	return depth;

}

void code::statements_block_labels ( translation& t ) {

	int32_t end = read_close_of ( t, t.at - 1 );

	while ( piece_is ( read_peek ( t ), "__label__" ) ) {

		do {

			int32_t place = ++t.at;
			int32_t name = read_name ( t );
			stock::writer alias;

			if ( name < 0 ) {

				read_problem ( t, place, "__label__ needs the name of a label" );
				read_skip_statement ( t );

				return;

			}

			alias.add ( names_letters ( t.names, name ) ).letter ( '@' ).number ( place );

			block_label& made = t.block_labels.emplace ( );

			made.name = name;
			made.alias = names_intern ( t.names, alias.get ( ), alias.size ( ) );
			made.first = place;
			made.end = end;

		} while ( read_mark ( t, "," ) );

		read_expect ( t, ";" );

	}

}

int32_t code::statements_label_name ( const translation& t, int32_t name ) {

	for ( int32_t i = t.block_labels.count ( ) - 1; i >= 0; i-- )
		if ( t.block_labels [ i ].name == name && t.block_labels [ i ].first <= t.at && t.at < t.block_labels [ i ].end )
			return t.block_labels [ i ].alias;

	return name;

}

void code::statements_goto ( translation& t, int32_t name, int32_t place ) {

	int32_t block = statements_label ( t, name, place, false );

	if ( t.emit < 0 || block < 0 )
		return;

	for ( const label_entry& one : t.emissions [ t.emit ].labels ) {

		if ( one.name != name || !one.defined )
			continue;

		stock::list < cleanup_entry > live = t.emissions [ t.emit ].cleanups;

		cleanup_unwind_list ( t, live, statements_shared_depth ( live, one.live ), -1, place );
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

void code::statements_deduce_result ( translation& t, int32_t type ) {

	emission& here = t.emissions [ t.emit ];
	const type_entry shape = types_at ( t.types, t.functions [ here.function ].type );
	stock::list < int32_t > parameters;
	bool member = calls_is_member ( t, here.function );

	here.deduce_result = false;
	here.result_type = type;
	here.memory_result = passing_in_memory ( t, type, member );
	parameters.add ( t.types.lists.data ( ) + shape.first, shape.count );
	t.functions [ here.function ].type = types_function ( t.types, type, parameters.data ( ), parameters.count ( ), shape.variadic, shape.qualifiers );

	ir_function& into = t.module.functions [ here.ir ];

	into.result = passing_result ( t, type, member );
	into.returning = here.memory_result ? 0 : passing_result_flags ( t, type );

	if ( here.memory_result )
		passing_insert ( t, member && t.module.system == os::system_kind::WINDOWS ? 1 : 0, passing_placed ( t, type, member ) );

}

int32_t code::statements_returned_name ( translation& t, int32_t place ) {

	if ( t.tokens [ place ].kind != token_kind::NAME || !piece_mark ( t.tokens [ place + 1 ], ";" ) )
		return -1;

	int32_t found = scopes_find ( t, t.current, t.tokens [ place ].name );

	if ( found < 0 || t.symbols [ found ].kind != symbol_kind::VARIABLE )
		return -1;

	const variable& one = t.variables [ t.symbols [ found ].entity ];

	return one.emission == t.emit && !one.reference && ( one.storage == storage_kind::LOCAL || one.storage == storage_kind::PARAMETER ) ? found : -1;

}

void code::statements_return_object ( translation& t, operand& value, int32_t named, int32_t mark, int32_t place ) {

	int32_t index = t.emit;
	int32_t result = types_unqualified ( t.types, t.emissions [ index ].result_type );
	bool memory = t.emissions [ index ].memory_result;
	init_place at;

	if ( overloads_fit ( t, value, result ).rank == CONVERT_NONE && !convert_same_unqualified ( t, value.type, result ) ) {

		stock::writer message;

		message.add ( "cannot return " );
		scopes_write_type ( t, value.type, message );
		message.add ( " from a function that returns " );
		scopes_write_type ( t, result, message );
		read_problem ( t, place, message );

		return;

	}

	value.lvalue = value.lvalue && named < 0;
	at.address = memory ? t.emissions [ index ].sret : lower_slot ( t, passing_result_room ( passing_shape ( t, result ) ), scopes_align ( t, result ) );

	if ( memory && lower_live ( t ) ) {

		return_site& here = t.emissions [ index ].sites.emplace ( );

		here.scope = t.current;
		here.seen = t.variables.count ( );

		if ( named >= 0 && t.variables [ t.symbols [ named ].entity ].storage == storage_kind::LOCAL && convert_same_unqualified ( t, value.type, result ) ) {

			int32_t in_place = lower_block ( t );
			int32_t moved = lower_block ( t );

			here.variable = t.symbols [ named ].entity;
			here.home = t.symbols [ named ].scope;
			here.choice = lower_constant ( t, ir_type::B, 0 );
			lower_branch ( t, here.choice, in_place, moved );
			lower_enter ( t, in_place );
			statements_leave ( t, at.address, mark, value.value, place );
			lower_enter ( t, moved );

		}

	}

	initialize_from ( t, at, result, value, place );
	statements_leave ( t, memory ? at.address : passing_returned ( t, result, at.address ), mark, -1, place );

}

bool code::statements_visible ( const translation& t, const return_site& named, const return_site& other ) {

	if ( named.variable == other.variable || named.variable >= other.seen )
		return false;

	for ( int32_t walk = other.scope; walk >= 0; walk = t.scopes [ walk ].parent )
		if ( walk == named.home )
			return true;

	return false;

}

void code::statements_place_returned ( translation& t ) {

	const stock::list < return_site > sites = t.emissions [ t.emit ].sites;

	for ( int32_t i = 0; i < sites.count ( ); i++ ) {

		bool alone = sites [ i ].variable >= 0;

		for ( int32_t k = 0; k < sites.count ( ) && alone; k++ )
			alone = !statements_visible ( t, sites [ i ], sites [ k ] ) && !( k < i && sites [ k ].variable == sites [ i ].variable );

		if ( !alone )
			continue;

		const variable kept = t.variables [ sites [ i ].variable ];

		if ( !lower_place_slot ( t, kept.address, t.emissions [ t.emit ].sret, scopes_size ( t, kept.type ) ) )
			continue;

		for ( const return_site& one : sites )
			if ( one.variable == sites [ i ].variable )
				lower_function ( t )->values [ one.choice ].number = 1;

	}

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

	if ( coroutines_inside ( t ) ) {

		read_problem ( t, place, "a function that suspends returns with co_return" );
		read_skip_statement ( t );
		return;

	}

	if ( read_take_mark ( t, ";" ) ) {

		if ( t.emissions [ index ].unchosen > 0 )
			return;

		if ( t.emissions [ index ].deduce_result )
			statements_deduce_result ( t, types_builtin ( type_kind::VOID ) );

		if ( types_kind ( t.types, t.emissions [ index ].result_type ) != type_kind::VOID )
			read_problem ( t, place, "this function must return a value" );

		statements_leave ( t, -1, mark, -1, place );

		return;

	}

	operand value;

	place = t.at;

	if ( read_mark ( t, "{" ) ) {

		if ( t.emissions [ index ].deduce_result ) {

			read_problem ( t, place, "a result type cannot be worked out from { }" );
			read_skip_statement ( t );

			return;

		}

		value = calls_braced ( t, expressions_braced ( t ), t.emissions [ index ].result_type, place );

	} else {

		value = expressions_parse ( t );

	}

	read_expect ( t, ";" );

	if ( expressions_is_bad ( value ) || ( t.emissions [ index ].unchosen > 0 && t.emissions [ index ].deduce_result ) )
		return;

	statements_return_value ( t, value, statements_returned_name ( t, place ), mark, place );

}

void code::statements_return_value ( translation& t, operand value, int32_t named, int32_t mark, int32_t place ) {

	int32_t index = t.emit;

	if ( t.emissions [ index ].deduce_result ) {

		int32_t declared = t.emissions [ index ].result_type;
		int32_t deduced = closures_is_exact ( t, declared ) ? expressions_type_of ( t, value, place, t.at - 1 ) : closures_deduce ( t, declared, value );

		if ( deduced == 0 ) {

			read_problem ( t, place, "this value does not fit the result type written with auto" );

			return;

		}

		statements_deduce_result ( t, deduced );

	}

	int32_t result = t.emissions [ index ].result_type;

	if ( types_kind ( t.types, result ) == type_kind::VOID ) {

		if ( types_kind ( t.types, value.type ) != type_kind::VOID )
			read_problem ( t, place, "a void function cannot return a value" );

		statements_leave ( t, -1, mark, -1, place );

		return;

	}

	if ( types_is_reference ( t.types, result ) ) {

		if ( value.kind != operand_kind::ADDRESS && value.kind != operand_kind::OVERLOADS ) {

			read_problem ( t, place, "this function returns a reference and needs a value with an address" );

			return;

		}

		statements_leave ( t, initialize_reference ( t, result, value, false, place ), mark, -1, place );

		return;

	}

	if ( types_is_record ( t.types, result ) ) {

		statements_return_object ( t, value, named, mark, place );

		return;

	}

	operand converted = convert_to ( t, value, result, place, false );

	if ( expressions_is_bad ( converted ) )
		return;

	int32_t returned = convert_materialize ( t, converted );

	if ( t.emissions [ index ].memory_result ) {

		lower_store ( t, t.emissions [ index ].sret, returned );
		returned = t.emissions [ index ].sret;

	}

	statements_leave ( t, returned, mark, -1, place );

}