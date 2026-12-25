#include "workshop/views/console/console.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/scroller/scroller.h"
#include "play/typing/typing.h"
#include "stock/math/scalar/scalar.h"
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

	if ( typing )
		views_console_past ( made );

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

		ui.focus = ui.nodes [ field ].id;
		ui.nodes [ field ].focused = true;
		ui.nodes [ field ].words = stock::text ( );
		ui.nodes [ field ].caret = 0;
		views_console_write ( made, stock::text ( ) );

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
		views_console_run ( made, pending );

}

bool workshop::views_console_plays ( const shell& made ) {

	return made.at && made.at->play && made.at->play->playing && made.at->play->in;

}

void workshop::views_console_run ( shell& made, const stock::text& line ) {

	int32_t space = line.find ( " " );
	stock::text word = space < 0 ? line : line.part ( 0, space );

	if ( made.console_past.empty ( ) || made.console_past.back ( ) != line )
		made.console_past.push ( line );

	if ( made.console_past.count ( ) > CONSOLE_PAST )
		made.console_past.remove ( 0 );

	made.console_back = 0;

	if ( views_console_plays ( made ) && made.registry && !actions_find ( *made.registry, word.get ( ) ) )
		shell_act ( made, action_line ( "play_type" ).text ( "line", line ) );
	else
		shell_act ( made, line.get ( ) );

}

void workshop::views_console_past ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t back = made.console_back;

	if ( ui.keys.up )
		back++;

	if ( ui.keys.down )
		back--;

	back = stock::clamp ( back, 0, made.console_past.count ( ) );

	if ( back == made.console_back )
		return;

	made.console_back = back;
	views_console_write ( made, back > 0 ? made.console_past [ made.console_past.count ( ) - back ] : stock::text ( ) );

}

void workshop::views_console_write ( shell& made, const stock::text& words ) {

	made.ui.editing = words;
	made.ui.caret = words.size ( );
	made.ui.anchor = -1;

}

void workshop::views_console_matches ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t space = ui.editing.find ( " " );
	stock::text word = space < 0 ? ui.editing : ui.editing.part ( 0, space );
	stock::list < const action_definition* > found;
	stock::list < play::typing_entry > offered;

	if ( views_console_plays ( made ) )
		play::typing_offers ( *made.at->play->in, word, offered );

	actions_search ( *made.registry, *made.at, word.get ( ), false, found );

	if ( space < 0 && ui.keys.tab && !offered.empty ( ) )
		views_console_write ( made, stock::writer ( ).add ( offered [ 0 ].name ).letter ( ' ' ).take ( ) );
	else if ( space < 0 && ui.keys.tab && !found.empty ( ) )
		views_console_write ( made, stock::writer ( ).add ( found [ 0 ]->name ).letter ( ' ' ).take ( ) );

	int32_t shown = stock::min ( offered.count ( ), CONSOLE_MATCHES );

	for ( int32_t i = 0; i < shown; i++ ) {

		stock::writer line;

		line.add ( offered [ i ].name );

		if ( !offered [ i ].command )
			line.add ( " " ).add ( offered [ i ].value );

		if ( !offered [ i ].tip.empty ( ) )
			line.add ( "   " ).add ( offered [ i ].tip );

		gui::label_name ( ui, line.get ( ), i == 0 ? gui::tone::ACCENT : gui::tone::TEXT_DIM, 2000 + i );

	}

	for ( int32_t i = 0; i < found.count ( ) && i + shown < CONSOLE_MATCHES; i++ ) {

		stock::writer line;

		line.add ( found [ i ]->name ).add ( "   " ).add ( found [ i ]->title );

		if ( !found [ i ]->arguments.empty ( ) ) {

			line.add ( "   " );

			for ( const action_argument& argument : found [ i ]->arguments )
				line.add ( argument.required ? "" : "[" ).add ( argument.name ).add ( argument.required ? " " : "] " );

		}

		gui::label ( ui, line.get ( ), i + shown == 0 ? gui::tone::ACCENT : gui::tone::TEXT_DIM, 1000 + i );

	}

}