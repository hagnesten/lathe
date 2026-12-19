#include "workshop/history/history.h"
#include "workshop/journal/journal.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

void workshop::history_register ( action_registry& registry ) {

	stock::text why;
	stock::list < action_argument > step;
	action_definition made;

	step.push ( actions_argument ( "step", argument_kind::WHOLE, "How many steps of the history are done after going there: 0 is the scene as it was opened, the count of steps is the newest", true, nullptr ) );
	step [ 0 ].least = 0.0;
	made.journaled = false;
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	made.name = stock::text ( "edit_history" );
	made.title = stock::text ( "Go to history step" );
	made.description = stock::text ( "Undoes or redoes as many steps as it takes to reach a step of the scene's history, as clicking it in the History view does. The steps after it stay until something new is done." );
	made.keywords = stock::text ( "undo redo history steps rewind back forward journal" );
	made.arguments = step;
	made.run = history_go;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.name = stock::text ( "edit_history_list" );
	made.title = stock::text ( "List history" );
	made.description = stock::text ( "Lists the scene's history, one step per line with its number, title and who did it; the current step is marked with *, the saved one with saved." );
	made.keywords = stock::text ( "undo redo history steps journal list" );
	made.run = history_list;
	actions_register ( registry, made, why );

}

bool workshop::history_go ( action_context& at, const action_values& given, action_result& out ) {

	int64_t wanted = 0;
	const char* said = given.get ( "step" );

	if ( !said || !stock::scan_number ( said, stock::length ( said ), wanted ).fine || wanted < 0 || wanted > at.doc->steps.count ( ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the history has steps 0 to " ).number ( at.doc->steps.count ( ) ).get ( ) );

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

		out.message = stock::text ( stock::writer ( ).add ( "stopped at step " ).number ( at.doc->at ).add ( ": " ).add ( at.doc->problem ).get ( ) );

		return false;

	}

	at.selection.clear ( );
	out.value = stock::text ( stock::writer ( ).number ( wanted ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( wanted < from ? "went back to step " : wanted > from ? "went forward to step " : "already at step " ).number ( wanted ).get ( ) );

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
	out.message = stock::text ( stock::writer ( ).number ( at.doc->steps.count ( ) ).add ( at.doc->steps.count ( ) == 1 ? " step, at " : " steps, at " ).number ( at.doc->at ).get ( ) );

	return true;

}