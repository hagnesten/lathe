#include "code/compile/front/statements/computed/computed.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/statements/jumps/jumps.h"
#include "code/compile/front/types/types.h"

code::operand code::computed_label ( translation& t ) {

	int32_t place = t.at++;
	int32_t name = read_name ( t );

	if ( name < 0 ) {

		read_problem ( t, place, "&& in front of a value needs the name of a label" );

		return expressions_bad ( );

	}

	return convert_constant ( types_pointer ( t.types, types_builtin ( type_kind::VOID ) ), statements_label_name ( t, name ) );

}

void code::computed_goto ( translation& t ) {

	int32_t place = t.at++;
	operand target = convert_to ( t, expressions_parse ( t ), types_pointer ( t.types, types_builtin ( type_kind::VOID ) ), place, false );

	if ( expressions_is_bad ( target ) || t.emit < 0 )
		return;

	if ( !t.emissions [ t.emit ].cleanups.empty ( ) ) {

		read_problem ( t, place, "a goto to a computed label cannot leave objects with destructors" );

		return;

	}

	if ( t.emissions [ t.emit ].chooser < 0 ) {

		t.emissions [ t.emit ].chosen_label = lower_slot ( t, 8, 8 );
		t.emissions [ t.emit ].chooser = lower_block ( t );

	}

	lower_store ( t, t.emissions [ t.emit ].chosen_label, convert_materialize ( t, target ) );
	lower_jump ( t, t.emissions [ t.emit ].chooser );

}

void code::computed_finish ( translation& t ) {

	const emission& here = t.emissions [ t.emit ];

	if ( here.chooser < 0 )
		return;

	lower_enter ( t, here.chooser );

	int32_t chosen = lower_load ( t, ir_type::I64, here.chosen_label );

	for ( const label_entry& one : here.labels ) {

		int32_t next = lower_block ( t );

		lower_branch ( t, lower_add ( t, ir_op::EQ, ir_type::B, chosen, lower_constant ( t, ir_type::I64, one.name ) ), one.block, next );
		lower_enter ( t, next );

	}

	lower_add ( t, ir_op::TRAP, ir_type::NONE );

}