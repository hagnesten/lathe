#include "workshop/views/console/console.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/scroller/scroller.h"
#include "stock/strings/writer/writer.h"

void workshop::views_console ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "console", gui::tone::PANEL, made.look.space_small, made.look.space );
	stock::text pending;

	gui::grow ( ui, box, 1.0f );

	int32_t lines = gui::scroller ( ui, "lines", made.look.space_small );

	if ( made.log.count ( ) != made.log_seen ) {

		ui.nodes [ lines ].scroll = NODES_FAR;
		made.log_seen = made.log.count ( );

	}

	if ( made.log.empty ( ) )
		gui::label ( ui, "Nothing has happened yet", gui::tone::TEXT_DIM );

	for ( int32_t i = 0; i < made.log.count ( ); i++ ) {

		int32_t line = gui::label ( ui, made.log [ i ].get ( ), i + 1 == made.log.count ( ) ? gui::tone::TEXT : gui::tone::TEXT_DIM, i );

		ui.nodes [ line ].cut_middle = true;

	}

	gui::end ( ui );

	bool typing = ui.focus != 0 && ui.focus == gui::nodes_id ( ui, "command", 0 );

	if ( typing && !ui.editing.empty ( ) && made.registry && made.at )
		views_console_matches ( made );

	stock::text typed;
	int32_t field = ui.nodes.count ( );

	gui::field_end how = gui::text_field ( ui, "command", made.console_typed.get ( ), typed );

	if ( how == gui::field_end::LEFT )
		made.console_typed = typed;
	else if ( how != gui::field_end::NONE )
		made.console_typed = stock::text ( );

	if ( how == gui::field_end::ENTERED ) {

		int32_t end = typed.size ( );

		while ( end > 0 && typed [ end - 1 ] == ' ' )
			end--;

		if ( end > 0 )
			pending = typed.part ( 0, end );

	}

	gui::field_hint ( ui, field, "Run an action; Tab completes" );

	if ( !made.console_wants.empty ( ) ) {

		ui.focus = ui.nodes [ field ].id;
		ui.editing = made.console_wants;
		ui.caret = ui.editing.size ( );
		made.console_wants = stock::text ( );

	}

	gui::end ( ui );

	if ( !pending.empty ( ) )
		shell_act ( made, pending.get ( ) );

}

void workshop::views_console_matches ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t space = ui.editing.find ( " " );
	stock::text word = space < 0 ? ui.editing : ui.editing.part ( 0, space );
	stock::list < const action_definition* > found;

	actions_search ( *made.registry, *made.at, word.get ( ), false, found );

	if ( space < 0 && ui.keys.tab && !found.empty ( ) ) {

		ui.editing = stock::text ( stock::writer ( ).add ( found [ 0 ]->name ).letter ( ' ' ).get ( ) );
		ui.caret = ui.editing.size ( );

	}

	for ( int32_t i = 0; i < found.count ( ) && i < CONSOLE_MATCHES; i++ ) {

		stock::writer line;

		line.add ( found [ i ]->name ).add ( "   " ).add ( found [ i ]->title );

		if ( !found [ i ]->arguments.empty ( ) ) {

			line.add ( "   " );

			for ( const action_argument& argument : found [ i ]->arguments )
				line.add ( argument.required ? "" : "[" ).add ( argument.name ).add ( argument.required ? " " : "] " );

		}

		gui::label ( ui, line.get ( ), i == 0 ? gui::tone::ACCENT : gui::tone::TEXT_DIM, 1000 + i );

	}

}