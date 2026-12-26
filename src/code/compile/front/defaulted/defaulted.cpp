#include "code/compile/front/defaulted/defaulted.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/expressions/primary/primary.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/statements/jumps/jumps.h"
#include "code/compile/front/system_layout/shared/shared.h"
#include "code/compile/front/types/types.h"

bool code::defaulted_copies ( const translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	return one.completed && ( one.flags & FUNCTION_CONSTRUCTOR ) != 0 && types_at ( t.types, one.type ).count > 0;

}

bool code::defaulted_has_body ( const translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	return one.completed || ( ( one.flags & FUNCTION_DEFAULTED ) != 0 && one.record >= 0 && stock::equal ( names_letters ( t.names, one.name ), "operator=" ) );

}

void code::defaulted_shared ( translation& t, const operand& source, int32_t record_index, int32_t place ) {

	const stock::list < int32_t > vbases = t.records [ record_index ].vbases;
	const stock::list < int64_t > offsets = t.records [ record_index ].vbase_offsets;
	int32_t most_derived = t.emissions [ t.emit ].most_derived;

	if ( vbases.empty ( ) || most_derived < 0 || !lower_live ( t ) )
		return;

	int32_t self = t.emissions [ t.emit ].this_value;
	int32_t build = lower_block ( t );
	int32_t after = lower_block ( t );
	int32_t flag = t.exceptions ? lower_flag ( t ) : -1;
	int32_t depth = cleanup_depth ( t );

	lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, most_derived, lower_constant ( t, ir_type::I32, 0 ) ), build, after );
	lower_enter ( t, build );
	initialize_copy_vbases ( t, self, source, record_index, place );
	cleanup_let_go ( t, depth );

	if ( flag >= 0 )
		lower_store ( t, flag, lower_constant ( t, ir_type::I8, 1 ) );

	lower_jump ( t, after );
	lower_enter ( t, after );

	for ( int32_t i = 0; i < vbases.count ( ) && flag >= 0; i++ ) {

		shared_tables before = shared_enter ( t, record_index, vbases [ i ], self, offsets [ i ] );

		cleanup_hold ( t, lower_offset ( t, self, offsets [ i ] ), t.records [ vbases [ i ] ].type, true, flag );
		shared_leave ( t, before );

	}

}

void code::defaulted_write ( translation& t, int32_t function_index ) {

	const function one = t.functions [ function_index ];
	const type_entry shape = types_at ( t.types, one.type );

	if ( shape.count == 0 )
		return;

	int32_t type = t.records [ one.record ].type;
	int32_t taken = t.types.lists [ shape.first ];
	operand source = expressions_variable ( t, t.variables.count ( ) - 1, one.place );
	operand target;

	source.lvalue = types_kind ( t.types, taken ) != type_kind::RVALUE;
	target.kind = operand_kind::ADDRESS;
	target.lvalue = true;
	target.type = type;
	target.value = t.emissions [ t.emit ].this_value;
	target.place = one.place;

	if ( ( one.flags & FUNCTION_CONSTRUCTOR ) == 0 ) {

		initialize_assign_members ( t, target, source, one.record, one.place );
		statements_return_value ( t, target, -1, 0, one.place );

		return;

	}

	int32_t depth = cleanup_depth ( t );

	defaulted_shared ( t, source, one.record, one.place );

	if ( t.records [ one.record ].is_union )
		lower_copy ( t, target.value, source.value, scopes_copy_size ( t, type ) );
	else
		initialize_copy_fields ( t, target.value, source, one.record, one.place );

	calls_store_vfptr ( t, target.value, type );
	cleanup_let_go ( t, depth );

}