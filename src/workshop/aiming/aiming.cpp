#include "workshop/aiming/aiming.h"
#include "code/errands/errands.h"
#include "stock/strings/writer/writer.h"
#include "workshop/measuring/measuring.h"

void workshop::aiming_drop ( aim_state& state ) {

	state = aim_state ( );

}

bool workshop::aiming_hold ( action_context& at, const action_values&, action_result& out ) {

	const code::errand* found = code::errands_find ( at.running );

	if ( !found || !found->aims || !at.aims ) {

		out.message = stock::text ( "the game's code no longer has this tool; build it again" );

		return false;

	}

	bool held = !( at.aims->tool == found->name );

	aiming_drop ( *at.aims );

	if ( held )
		at.aims->tool = found->name;

	if ( held && at.measure )
		*at.measure = measure_state ( );

	out.message = stock::writer ( ).add ( held ? "holding " : "put down " ).add ( found->title ).add ( held ? "; Escape puts it down" : "" ).take ( );

	return true;

}