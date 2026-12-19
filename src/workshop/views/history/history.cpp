#include "workshop/views/history/history.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/scroller/scroller.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_history ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "history", gui::tone::PANEL, made.look.space_small, made.look.space );
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );

	if ( !made.doc ) {

		gui::label ( ui, "No scene is open", gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	stock::writer heading;

	heading.number ( made.doc->steps.count ( ) ).add ( made.doc->steps.count ( ) == 1 ? " step" : " steps" ).add ( made.play.playing ? "; stop the game to go back" : "; click one to go back or forward to it" );
	gui::label ( ui, heading.get ( ), gui::tone::TEXT_DIM );

	int32_t list = gui::scroller ( ui, "history rows", 0.0f );
	stock::text opened ( stock::writer ( ).add ( "Opened " ).add ( stock::path_name ( made.doc->name ) ).get ( ) );

	gui::grow ( ui, list, 1.0f );

	if ( made.doc->steps.count ( ) != made.history_seen ) {

		ui.nodes [ list ].scroll = NODES_FAR;
		made.history_seen = made.doc->steps.count ( );

	}

	views_history_row ( made, 0, opened.get ( ), "", wanted );

	for ( int32_t i = 0; i < made.doc->steps.count ( ); i++ )
		views_history_row ( made, i + 1, made.doc->steps [ i ].title.get ( ), made.doc->steps [ i ].actor.get ( ), wanted );

	gui::end ( ui );
	gui::end ( ui );

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );

}

void workshop::views_history_row ( shell& made, int32_t step, const char* title, const char* actor, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::writer key;
	stock::writer number;
	bool current = made.doc->at == step;
	bool undone = step > made.doc->at;
	bool saved = made.doc->saved == step;

	key.add ( "history " ).number ( step );
	number.number ( step );

	int32_t row = gui::row ( ui, key.get ( ), made.look.space, made.look.space_small );
	bool clicked = gui::nodes_press ( ui, row );
	bool hovered = ui.nodes [ row ].hovered;

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].radius = made.look.radius;
	ui.nodes [ row ].fill = current ? gui::tone::ACCENT_SOFT : hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
	ui.nodes [ row ].want_height = made.look.control_height;
	gui::size ( ui, gui::label ( ui, number.get ( ), gui::tone::TEXT_DIM ), HISTORY_NUMBER_WIDTH, 0.0f );
	gui::icon ( ui, "mark", step == 0 ? gui::glyph::SCENE : undone ? gui::glyph::REDO : gui::glyph::UNDO, ICON_SIZE, undone ? gui::tone::TEXT_DIM : gui::tone::TEXT );

	int32_t named = gui::label ( ui, title, undone ? gui::tone::TEXT_DIM : gui::tone::TEXT );

	gui::grow ( ui, named, 1.0f );
	ui.nodes [ named ].cut_end = true;

	if ( actor && actor [ 0 ] )
		gui::label ( ui, actor, gui::tone::TEXT_DIM );

	if ( saved ) {

		int32_t at = gui::icon ( ui, "saved", gui::glyph::SAVE, ICON_SIZE, gui::tone::TEXT_DIM );

		gui::tip ( ui, at, "The scene on disk is this step" );

	}

	gui::end ( ui );

	if ( clicked && !current && !made.play.playing )
		wanted = stock::text ( stock::writer ( ).add ( "edit_history step=" ).number ( step ).get ( ) );

}