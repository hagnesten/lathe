#include "workshop/history/history.h"
#include "workshop/journal/journal.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

void workshop::history_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "edit_history",
			.title = "Go to history step",
			.description = "Undoes or redoes as many steps as it takes to reach a step of the scene's history, as clicking it in the History view does. The steps after it stay until something new is done.",
			.keywords = "undo redo history steps rewind back forward journal",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.journaled = false,
			.run = history_go,
			.arguments = { { .name = "step", .kind = argument_kind::WHOLE, .tip = "How many steps of the history are done after going there: 0 is the scene as it was opened, the count of steps is the newest", .required = true, .least = 0.0 } }
		},
		{
			.name = "edit_history_list",
			.title = "List history",
			.description = "Lists the scene's history, one step per line with its number, title and who did it; the current step is marked with *, the saved one with saved.",
			.keywords = "undo redo history steps journal list",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.journaled = false,
			.run = history_list
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::history_go ( action_context& at, const action_values& given, action_result& out ) {

	int64_t wanted = 0;
	const char* said = given.get ( "step" );

	if ( at.doc->shared ) {

		out.message = stock::text ( "in a shared scene only your own steps can be undone, one at a time" );

		return false;

	}

	if ( !said || !stock::scan_number ( said, stock::length ( said ), wanted ).fine || wanted < 0 || wanted > at.doc->steps.count ( ) ) {

		out.message = stock::writer ( ).add ( "the history has steps 0 to " ).number ( at.doc->steps.count ( ) ).take ( );

		return false;

	}

	int32_t from = at.doc->at;

	while ( at.doc->at > wanted )
		if ( !journal_undo ( *at.doc ) )
			break;

	while ( at.doc->at < wanted )
		if ( !journal_redo ( *at.doc ) )
			break;

	if ( at.doc->at != wanted ) {

		out.message = stock::writer ( ).add ( "stopped at step " ).number ( at.doc->at ).add ( ": " ).add ( at.doc->problem ).take ( );

		return false;

	}

	at.selection.clear ( );
	out.value = stock::writer ( ).number ( wanted ).take ( );
	out.message = stock::writer ( ).add ( wanted < from ? "went back to step " : wanted > from ? "went forward to step " : "already at step " ).number ( wanted ).take ( );

	return true;

}

bool workshop::history_list ( action_context& at, const action_values& given, action_result& out ) {

	stock::writer lines;

	lines.number ( 0 ).add ( at.doc->at == 0 ? " * " : "   " ).add ( "opened " ).add ( at.doc->name ).add ( at.doc->saved == 0 ? " saved" : "" ).letter ( '\n' );

	for ( int32_t i = 0; i < at.doc->steps.count ( ); i++ ) {

		const journal_step& one = at.doc->steps [ i ];

		lines.number ( i + 1 ).add ( at.doc->at == i + 1 ? " * " : "   " ).add ( one.title );

		if ( !one.actor.empty ( ) )
			lines.add ( " by " ).add ( one.actor );

		lines.add ( at.doc->saved == i + 1 ? " saved" : "" ).letter ( '\n' );

	}

	out.value = stock::text ( lines.get ( ), lines.size ( ) );
	out.message = stock::writer ( ).number ( at.doc->steps.count ( ) ).add ( at.doc->steps.count ( ) == 1 ? " step, at " : " steps, at " ).number ( at.doc->at ).take ( );

	return true;

}