#include "code/compile/front/exceptions/pads/pads.h"
#include "code/compile/front/exceptions/support/support.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/lower/lower.h"

int32_t code::pads_slot ( translation& t ) {

	ir_function& into = *lower_function ( t );

	if ( into.exception_slot < 0 ) {

		int32_t handler = support_function ( t, SUPPORT_HANDLER );
		int32_t slot = lower_slot ( t, SUPPORT_LANDING_SIZE, 16 );

		lower_volatile ( t, slot );
		lower_function ( t )->exception_slot = slot;
		lower_function ( t )->handler = handler;

		return slot;

	}

	return into.exception_slot;

}

int32_t code::pads_step ( emission& here, int32_t parent, const cleanup_entry& entry, int32_t tried, int32_t known ) {

	if ( known >= 0 && here.steps [ known ].parent == parent )
		return known;

	pad_step& made = here.steps.emplace ( );

	made.parent = parent;
	made.entry = entry;
	made.tried = tried;

	return here.steps.count ( ) - 1;

}

int32_t code::pads_chain ( emission& here ) {

	int32_t step = -1;
	int32_t next = 0;

	for ( int32_t i = 0; i <= here.cleanups.count ( ); i++ ) {

		for ( ; next < here.tries.count ( ) && ( here.tries [ next ].done || here.tries [ next ].depth == i ); next++ )
			if ( !here.tries [ next ].done )
				step = here.tries [ next ].step = pads_step ( here, step, cleanup_entry ( ), next, here.tries [ next ].step );

		if ( i < here.cleanups.count ( ) )
			step = here.cleanups [ i ].step = pads_step ( here, step, here.cleanups [ i ], -1, here.cleanups [ i ].step );

	}

	for ( cleanup_entry& one : here.temporaries )
		step = one.step = pads_step ( here, step, one, -1, one.step );

	return step;

}

int32_t code::pads_land ( translation& t, int32_t step ) {

	emission& here = t.emissions [ t.emit ];
	int32_t& land = step >= 0 ? here.steps [ step ].land : here.ending;

	if ( land < 0 )
		land = lower_block ( t );

	return land;

}

void code::pads_guard ( translation& t, int32_t called ) {

	if ( !t.exceptions || called < 0 )
		return;

	emission& here = t.emissions [ t.emit ];
	int32_t step = here.unwinding ? -1 : pads_chain ( here );

	if ( step < 0 && !here.unwinding && !here.contains )
		return;

	int32_t pad = pads_land ( t, step );
	int32_t next = lower_block ( t );
	ir_instruction& call = lower_function ( t )->values [ called ];

	call.flags |= IR_INVOKE;
	call.extra = pad;
	lower_jump ( t, next );
	lower_enter ( t, next );

}

void code::pads_catches ( translation& t, int32_t step, int32_t block ) {

	const emission& here = t.emissions [ t.emit ];
	ir_function& into = *lower_function ( t );
	ir_pad made;

	made.block = block;
	made.first = into.catches.count ( );

	for ( int32_t walk = step; walk >= 0; walk = here.steps [ walk ].parent )
		if ( here.steps [ walk ].tried >= 0 )
			for ( const try_handler& one : here.tries [ here.steps [ walk ].tried ].handlers )
				into.catches.push ( { one.symbol, one.flags, one.choice } );

	if ( step < 0 || here.contains )
		into.catches.push ( { -1, IR_CATCH_ENDS, 0 } );

	made.count = into.catches.count ( ) - made.first;
	into.pads.push ( made );

}

int32_t code::pads_body ( translation& t, int32_t step ) {

	emission& here = t.emissions [ t.emit ];
	int32_t& body = step >= 0 ? here.steps [ step ].body : here.leaving;

	if ( body < 0 )
		body = lower_block ( t );

	return body;

}

void code::pads_choose ( translation& t, const try_entry& one ) {

	int32_t choice = lower_load ( t, ir_type::I32, lower_offset ( t, pads_slot ( t ), SUPPORT_LANDING_CHOICE ) );

	for ( const try_handler& handler : one.handlers ) {

		int32_t next = lower_block ( t );

		lower_branch ( t, lower_add ( t, ir_op::EQ, ir_type::B, choice, lower_constant ( t, ir_type::I32, handler.choice ) ), handler.block, next );
		lower_enter ( t, next );

	}

}

void code::pads_enter ( translation& t, int32_t block ) {

	lower_enter ( t, block );
	lower_add ( t, ir_op::SET_STACK, ir_type::NONE, lower_load ( t, ir_type::I64, lower_offset ( t, pads_slot ( t ), SUPPORT_LANDING_STACK ) ) );

}

void code::pads_finish ( translation& t ) {

	int32_t place = t.at;

	if ( !lower_live ( t ) )
		return;

	t.emissions [ t.emit ].unwinding = true;

	for ( int32_t i = t.emissions [ t.emit ].steps.count ( ) - 1; i >= 0; i-- ) {

		const pad_step one = t.emissions [ t.emit ].steps [ i ];

		if ( one.land >= 0 ) {

			pads_catches ( t, i, one.land );
			pads_enter ( t, one.land );
			lower_jump ( t, pads_body ( t, i ) );

		}

		if ( t.emissions [ t.emit ].steps [ i ].body < 0 )
			continue;

		lower_enter ( t, t.emissions [ t.emit ].steps [ i ].body );

		if ( one.tried >= 0 )
			pads_choose ( t, t.emissions [ t.emit ].tries [ one.tried ] );
		else
			cleanup_run ( t, one.entry, pads_slot ( t ), place );

		lower_jump ( t, pads_body ( t, one.parent ) );

	}

	if ( t.emissions [ t.emit ].ending >= 0 ) {

		pads_catches ( t, -1, t.emissions [ t.emit ].ending );
		pads_enter ( t, t.emissions [ t.emit ].ending );
		lower_jump ( t, pads_body ( t, -1 ) );

	}

	if ( t.emissions [ t.emit ].leaving >= 0 ) {

		lower_enter ( t, t.emissions [ t.emit ].leaving );
		support_call ( t, SUPPORT_RESUME, lower_load ( t, ir_type::I64, lower_offset ( t, pads_slot ( t ), SUPPORT_LANDING_BACK ) ), lower_constant ( t, ir_type::I64, 0 ) );
		lower_add ( t, ir_op::TRAP, ir_type::NONE );

	}

}