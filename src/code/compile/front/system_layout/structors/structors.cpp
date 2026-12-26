#include "code/compile/front/system_layout/structors/structors.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/declarations/special/special.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/statements/bodies/bodies.h"
#include "code/compile/front/system_layout/images/images.h"
#include "code/compile/front/system_layout/shared/shared.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/types/types.h"

code::structor_form code::structors_form ( const translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	if ( one.made == function_made::DELETING )
		return structor_form::DELETING;

	bool shares = one.record >= 0 && !t.records [ one.record ].vbases.empty ( );

	return one.made == function_made::BUILD_PART || ( one.made == function_made::WRITTEN && shares ) ? structor_form::PART : structor_form::WHOLE;

}

bool code::structors_takes_tables ( const translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	if ( t.module.system != os::system_kind::LINUX || one.record < 0 || t.records [ one.record ].vbases.empty ( ) )
		return false;

	return ( one.flags & ( FUNCTION_CONSTRUCTOR | FUNCTION_DESTRUCTOR ) ) != 0 && ( one.made == function_made::WRITTEN || one.made == function_made::BUILD_PART );

}

bool code::structors_wraps ( function_made made ) {

	return made == function_made::BUILD_WHOLE || made == function_made::BUILD_PART || made == function_made::DESTROY_WHOLE || made == function_made::DELETING;

}

int32_t code::structors_written ( translation& t, int32_t record_index ) {

	int32_t found = t.records [ record_index ].user_destructor ? cleanup_destructor ( t, record_index ) : -1;

	return found >= 0 && ( t.functions [ found ].flags & FUNCTION_DEFAULTED ) == 0 ? found : -1;

}

int32_t code::structors_add ( translation& t, int32_t record_index, int32_t target, function_made made ) {

	int32_t index = t.functions.count ( );
	function one;

	if ( target >= 0 ) {

		one = t.functions [ target ];
		one.flags &= ~( FUNCTION_CONSTEXPR | FUNCTION_VIRTUAL );

	} else {

		one.name = names_intern ( t.names, DECLARATIONS_DESTRUCTOR );
		one.scope = t.records [ record_index ].members;
		one.context = one.scope;
		one.record = record_index;
		one.type = types_function ( t.types, types_builtin ( type_kind::VOID ), nullptr, 0, false );
		one.flags = FUNCTION_INLINE | FUNCTION_DESTRUCTOR | ( linkage_internal_record ( t, record_index ) ? FUNCTION_INTERNAL : 0u );
		one.place = t.records [ record_index ].place;

	}

	one.made = made;
	one.target = target;
	one.body_first = -1;
	one.completed = false;
	one.symbol = -1;
	one.whole = -1;
	one.part = -1;
	one.requested = false;
	one.emitted = false;
	one.finished = false;
	t.functions.push ( one );

	return index;

}

int32_t code::structors_build ( translation& t, int32_t constructor, structor_form form ) {

	if ( t.records [ t.functions [ constructor ].record ].vbases.empty ( ) )
		return constructor;

	bool whole = form == structor_form::WHOLE;
	int32_t known = whole ? t.functions [ constructor ].whole : t.functions [ constructor ].part;

	if ( known >= 0 )
		return known;

	int32_t made = structors_add ( t, t.functions [ constructor ].record, constructor, whole ? function_made::BUILD_WHOLE : function_made::BUILD_PART );

	( whole ? t.functions [ constructor ].whole : t.functions [ constructor ].part ) = made;

	return made;

}

int32_t code::structors_destroy ( translation& t, int32_t record_index, structor_form form ) {

	int32_t written = structors_written ( t, record_index );

	if ( written >= 0 && form == structor_form::WHOLE && t.records [ record_index ].vbases.empty ( ) )
		return written;

	bool whole = form == structor_form::WHOLE;
	int32_t known = whole ? t.records [ record_index ].destroying : t.records [ record_index ].deleting;

	if ( known >= 0 )
		return known;

	int32_t made = structors_add ( t, record_index, written, whole ? function_made::DESTROY_WHOLE : function_made::DELETING );

	( whole ? t.records [ record_index ].destroying : t.records [ record_index ].deleting ) = made;

	return made;

}

void code::structors_begin ( translation& t, int32_t function_index ) {

	const function one = t.functions [ function_index ];
	int32_t given = t.emissions [ t.emit ].given_tables;
	int32_t self = t.emissions [ t.emit ].this_value;

	if ( given < 0 || one.made != function_made::WRITTEN )
		return;

	if ( one.flags & FUNCTION_DESTRUCTOR ) {

		shared_open ( t, one.record, self, given );

		return;

	}

	int32_t whole = lower_add ( t, ir_op::EQ, ir_type::B, given, lower_constant ( t, ir_type::I64, 0 ) );
	int32_t own = lower_symbol ( t, images_pointers ( t, one.record ) );

	t.emissions [ t.emit ].most_derived = lower_add ( t, ir_op::EXTEND_U, ir_type::I32, whole );
	shared_open ( t, one.record, self, lower_add ( t, ir_op::SELECT, ir_type::I64, whole, own, given ) );

}

void code::structors_emit ( translation& t, int32_t function_index ) {

	replay_state before;
	int32_t previous = t.emit;
	const function one = t.functions [ function_index ];
	const record owner = t.records [ one.record ];

	templates_save ( t, before );
	t.discard = false;
	t.pattern = false;
	t.functions [ function_index ].emitted = true;
	statements_begin ( t, function_index, -1 );

	int32_t self = t.emissions [ t.emit ].this_value;

	if ( one.made == function_made::BUILD_WHOLE || one.made == function_made::BUILD_PART ) {

		int32_t tables = one.made == function_made::BUILD_PART ? t.emissions [ t.emit ].given_tables : lower_constant ( t, ir_type::I64, 0 );

		if ( types_at ( t.types, one.type ).variadic )
			read_problem ( t, one.place, "a constructor of a class with virtual bases cannot end its parameters with ... yet" );

		calls_forward ( t, -1, calls_symbol ( t, one.target ), self, tables, -1 );

	} else if ( one.made == function_made::DESTROY_WHOLE ) {

		cleanup_hold_vbases ( t, self, one.record );
		cleanup_destroy_part ( t, self, owner.type, one.place );
		cleanup_vbases ( t, self, one.record, 0, one.place );

	} else if ( dynamic_destroying ( t, one.record ) >= 0 ) {

		dynamic_destroy_itself ( t, one.record, self, one.place );

	} else {

		dynamic_hold_release ( t, owner.type, { one.record, self, lower_constant ( t, ir_type::I64, owner.size ), owner.align } );
		cleanup_destroy ( t, self, owner.type, one.place );
		cleanup_next ( t, 0 );
		dynamic_release_from ( t, one.record, false, false, self, lower_constant ( t, ir_type::I64, owner.size ), owner.align, true, one.place );

	}

	lower_return ( t, -1 );
	statements_end ( t );
	t.emit = previous;
	templates_restore ( t, before );

}

void code::structors_beside ( translation& t, int32_t function_index ) {

	const function one = t.functions [ function_index ];

	if ( one.record < 0 || ( one.flags & FUNCTION_INLINE ) )
		return;

	if ( one.flags & FUNCTION_CONSTRUCTOR ) {

		calls_symbol ( t, structors_build ( t, function_index, structor_form::WHOLE ) );
		calls_symbol ( t, structors_build ( t, function_index, structor_form::PART ) );

	} else if ( one.flags & FUNCTION_DESTRUCTOR ) {

		calls_symbol ( t, structors_destroy ( t, one.record, structor_form::WHOLE ) );

		if ( one.flags & FUNCTION_VIRTUAL )
			calls_symbol ( t, structors_destroy ( t, one.record, structor_form::DELETING ) );

	}

}