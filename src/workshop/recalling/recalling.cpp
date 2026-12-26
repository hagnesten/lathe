#include "workshop/recalling/recalling.h"
#include "workshop/journal/journal.h"
#include "stock/strings/writer/writer.h"

void workshop::recalling_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "selection_back",
			.title = "Previous selection",
			.shape = gui::glyph::BACK,
			.description = "Selects again what was selected before. What is gone from the scene is passed over.",
			.menu = "Edit/Previous selection",
			.shortcut = "Alt+Left",
			.keywords = "back history last earlier return selected",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = recalling_back
		},
		{
			.name = "selection_forward",
			.title = "Next selection",
			.shape = gui::glyph::RIGHT,
			.description = "Selects again what was selected before Previous selection.",
			.menu = "Edit/Next selection",
			.shortcut = "Alt+Right",
			.keywords = "forward history later again selected",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = recalling_forward
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::recalling_same ( const stock::list < uint64_t >& a, const stock::list < uint64_t >& b ) {

	if ( a.count ( ) != b.count ( ) )
		return false;

	for ( int32_t i = 0; i < a.count ( ); i++ )
		if ( a [ i ] != b [ i ] )
			return false;

	return true;

}

void workshop::recalling_follow ( recall_state& state, const document* doc, const stock::list < uint64_t >& chosen, int64_t frame ) {

	if ( state.doc != doc ) {

		state = recall_state ( );
		state.doc = doc;

	}

	if ( !recalling_same ( state.waiting, chosen ) ) {

		state.waiting = chosen;
		state.since = frame;

	}

	if ( frame - state.since >= RECALLING_REST )
		recalling_keep ( state, chosen );

}

void workshop::recalling_keep ( recall_state& state, const stock::list < uint64_t >& chosen ) {

	if ( chosen.empty ( ) || ( state.at >= 0 && recalling_same ( state.steps [ state.at ].ids, chosen ) ) )
		return;

	while ( state.steps.count ( ) > state.at + 1 )
		state.steps.remove ( state.steps.count ( ) - 1 );

	if ( state.steps.count ( ) >= RECALLING_MOST )
		state.steps.remove ( 0 );

	recall_step made;

	made.ids = chosen;
	state.steps.push ( stock::move ( made ) );
	state.at = state.steps.count ( ) - 1;

}

bool workshop::recalling_go ( action_context& at, int32_t way, action_result& out ) {

	if ( !at.recall ) {

		out.message = stock::text ( "only the editor's window remembers what was selected" );

		return false;

	}

	recall_state& state = *at.recall;

	if ( state.doc != at.doc ) {

		state = recall_state ( );
		state.doc = at.doc;

	}

	recalling_keep ( state, at.selection );

	int32_t from = at.selection.empty ( ) && way < 0 ? state.at : state.at + way;

	for ( int32_t i = from; i >= 0 && i < state.steps.count ( ); i += way ) {

		stock::list < uint64_t > there;
		stock::writer value;

		for ( uint64_t id : state.steps [ i ].ids )
			if ( journal_entity ( *at.doc, id ).valid ( ) )
				there.push ( id );

		if ( there.empty ( ) || recalling_same ( there, at.selection ) )
			continue;

		state.at = i;
		state.steps [ i ].ids = there;
		state.waiting = there;
		at.selection = there;

		for ( int32_t j = 0; j < there.count ( ); j++ )
			value.add ( j > 0 ? " " : "" ).letter ( '@' ).natural ( there [ j ] );

		out.value = value.take ( );
		out.message = stock::writer ( ).number ( there.count ( ) ).add ( there.count ( ) == 1 ? " entity selected" : " entities selected" ).take ( );

		return true;

	}

	out.message = stock::text ( way < 0 ? "nothing was selected before" : "nothing was selected after" );

	return false;

}

bool workshop::recalling_back ( action_context& at, const action_values&, action_result& out ) {

	return recalling_go ( at, -1, out );

}

bool workshop::recalling_forward ( action_context& at, const action_values&, action_result& out ) {

	return recalling_go ( at, 1, out );

}