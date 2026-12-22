#include "code/compile/front/trail/trail.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"

void code::trail_enter ( translation& t, int32_t record_index, int32_t template_index, int32_t place ) {

	trail_step& made = t.trail.emplace ( );

	made.record = record_index;
	made.template_index = template_index;
	made.place = place;
	made.inside = t.emit >= 0 ? t.emissions [ t.emit ].function : -1;

}

void code::trail_leave ( translation& t ) {

	t.trail.pop ( );

}

void code::trail_write_functions ( translation& t, int32_t function_index, int32_t& left ) {

	for ( int32_t walk = function_index; walk >= 0 && left > 0; walk = t.functions [ walk ].asked_by ) {

		const function& one = t.functions [ walk ];

		if ( one.template_index < 0 && ( one.record < 0 || !scopes_templated ( t, one.record ) ) )
			return;

		stock::writer message;

		message.add ( "in " );
		calls_mangle ( t, walk, message );
		message.add ( ", which is used here" );
		read_note ( t, one.asked_at, message );
		left--;

	}

}

void code::trail_write ( translation& t ) {

	int32_t function_index = t.emit >= 0 ? t.emissions [ t.emit ].function : -1;
	int32_t left = TRAIL_MOST_NOTES;

	if ( t.told_function == function_index && t.told_steps == t.trail.count ( ) )
		return;

	t.told_function = function_index;
	t.told_steps = t.trail.count ( );
	trail_write_functions ( t, function_index, left );

	for ( int32_t i = t.trail.count ( ) - 1; i >= 0 && left > 0; i-- ) {

		const trail_step step = t.trail [ i ];
		stock::writer message;

		message.add ( "while making " );

		if ( step.record >= 0 )
			scopes_write_type ( t, t.records [ step.record ].type, message );
		else
			message.add ( "the template " ).add ( names_letters ( t.names, t.templates [ step.template_index ].name ) );

		read_note ( t, step.place, message );
		left--;
		trail_write_functions ( t, step.inside, left );

	}

}